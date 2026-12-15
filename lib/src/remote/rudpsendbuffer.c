// SPDX-License-Identifier: LicenseRef-AGPL-3.0-only-OpenSSL

#ifndef CHIAKI_UNIT_TEST

#include <chiaki/remote/rudpsendbuffer.h>
#include <chiaki/time.h>

#include <string.h>
#include <assert.h>
#ifdef _WIN32
#include <winsock2.h>
#else
#include <arpa/inet.h>
#endif

#define RUDP_DATA_RESEND_TIMEOUT_MS 400
#define RUDP_DATA_RESEND_WAKEUP_TIMEOUT_MS (RUDP_DATA_RESEND_TIMEOUT_MS/2)
#define RUDP_DATA_RESEND_TRIES_MAX 25

#endif

struct chiaki_rudp_send_buffer_packet_t
{
	ChiakiSeqNum16 seq_num;
	uint64_t tries;
	uint64_t last_send_ms; // chiaki_time_now_monotonic_ms()
	uint8_t *buf;
	size_t buf_size;
}; // ChiakiRudpSendBufferPacket

#ifndef CHIAKI_UNIT_TEST

static void *rudp_send_buffer_thread_func(void *user);

CHIAKI_EXPORT ChiakiErrorCode chiaki_rudp_send_buffer_init(ChiakiRudpSendBuffer *send_buffer, ChiakiRudp rudp, ChiakiLog *log, size_t size)
{
	ChiakiErrorCode err = chiaki_mutex_init(&send_buffer->mutex, false);
	if(err != CHIAKI_ERR_SUCCESS)
		return err;
	chiaki_mutex_lock(&send_buffer->mutex);
	send_buffer->rudp = rudp;
	send_buffer->log = log;

	send_buffer->packets = calloc(size, sizeof(ChiakiRudpSendBufferPacket));
	if(!send_buffer->packets)
	{
		chiaki_mutex_unlock(&send_buffer->mutex);
		err = CHIAKI_ERR_MEMORY;
		goto error_mutex;
	}
	send_buffer->packets_size = size;
	send_buffer->packets_count = 0;

	send_buffer->should_stop = false;
	chiaki_mutex_unlock(&send_buffer->mutex);
	err = chiaki_cond_init(&send_buffer->cond);
	if(err != CHIAKI_ERR_SUCCESS)
		goto error_packets;

	err = chiaki_thread_create(&send_buffer->thread, rudp_send_buffer_thread_func, send_buffer);
	if(err != CHIAKI_ERR_SUCCESS)
		goto error_cond;

	chiaki_thread_set_name(&send_buffer->thread, "Chiaki Rudp Send Buffer");

	return CHIAKI_ERR_SUCCESS;
error_cond:
	chiaki_cond_fini(&send_buffer->cond);
error_packets:
	free(send_buffer->packets);
error_mutex:
	chiaki_mutex_fini(&send_buffer->mutex);
	return err;
}

CHIAKI_EXPORT void chiaki_rudp_send_buffer_fini(ChiakiRudpSendBuffer *send_buffer)
{
	// should_stop must be written under the mutex, otherwise the wakeup can get lost
	// if the thread has just evaluated its predicate but not yet entered the wait.
	chiaki_mutex_lock(&send_buffer->mutex);
	send_buffer->should_stop = true;
	chiaki_mutex_unlock(&send_buffer->mutex);
	ChiakiErrorCode err = chiaki_cond_signal(&send_buffer->cond);
	assert(err == CHIAKI_ERR_SUCCESS);
	err = chiaki_thread_join(&send_buffer->thread, NULL);
	assert(err == CHIAKI_ERR_SUCCESS);

	for(size_t i=0; i<send_buffer->packets_count; i++)
		free(send_buffer->packets[i].buf);

	chiaki_cond_fini(&send_buffer->cond);
	chiaki_mutex_fini(&send_buffer->mutex);
	free(send_buffer->packets);
}

CHIAKI_EXPORT ChiakiErrorCode chiaki_rudp_send_buffer_push(ChiakiRudpSendBuffer *send_buffer, ChiakiSeqNum16 seq_num, uint8_t *buf, size_t buf_size)
{
	ChiakiErrorCode err = chiaki_mutex_lock(&send_buffer->mutex);
	if(err != CHIAKI_ERR_SUCCESS)
		return err;

	if(send_buffer->packets_count >= send_buffer->packets_size)
	{
		CHIAKI_LOGE(send_buffer->log, "Rudp Send Buffer overflow");
		err = CHIAKI_ERR_OVERFLOW;
		goto beach;
	}

	for(size_t i=0; i<send_buffer->packets_count; i++)
	{
		if(send_buffer->packets[i].seq_num == seq_num)
		{
			CHIAKI_LOGE(send_buffer->log, "Tried to push duplicate seqnum into Rudp Send Buffer");
			err = CHIAKI_ERR_INVALID_DATA;
			goto beach;
		}
	}

	ChiakiRudpSendBufferPacket *packet = &send_buffer->packets[send_buffer->packets_count++];
	packet->seq_num = seq_num;
	packet->tries = 0;
	packet->last_send_ms = chiaki_time_now_monotonic_ms();
	packet->buf = buf;
	packet->buf_size = buf_size;

	CHIAKI_LOGV(send_buffer->log, "Pushed seq num %#lx into Rudp Send Buffer", (unsigned long)seq_num);

	if(send_buffer->packets_count == 1)
	{
		// buffer was empty before, so it will sleep without timeout => WAKE UP!!
		chiaki_cond_signal(&send_buffer->cond);
	}

beach:
	if(err != CHIAKI_ERR_SUCCESS)
		free(buf);
	chiaki_mutex_unlock(&send_buffer->mutex);
	return err;
}

CHIAKI_EXPORT ChiakiErrorCode chiaki_rudp_send_buffer_ack(ChiakiRudpSendBuffer *send_buffer, ChiakiSeqNum16 seq_num, ChiakiSeqNum16 *acked_seq_nums, size_t *acked_seq_nums_count)
{
	ChiakiErrorCode err = chiaki_mutex_lock(&send_buffer->mutex);
	if(err != CHIAKI_ERR_SUCCESS)
		return err;

	if(acked_seq_nums_count)
		*acked_seq_nums_count = 0;

	size_t i;
	size_t shift = 0; // amount to shift back
	size_t shift_start = SIZE_MAX;
	for(i=0; i<send_buffer->packets_count; i++)
	{
		if(send_buffer->packets[i].seq_num == seq_num || chiaki_seq_num_16_lt(send_buffer->packets[i].seq_num, seq_num))
		{
			if(acked_seq_nums && acked_seq_nums_count)
				acked_seq_nums[(*acked_seq_nums_count)++] = send_buffer->packets[i].seq_num;

			free(send_buffer->packets[i].buf);
			if(shift_start == SIZE_MAX)
			{
				// first shift
				shift_start = i;
				shift = 1;
			}
			else if(shift_start + shift == i)
			{
				// still in the same gap
				shift++;
			}
			else
			{
				// new gap, do shift
				memmove(send_buffer->packets + shift_start,
						send_buffer->packets + shift_start + shift,
						(i - (shift_start + shift)) * sizeof(ChiakiRudpSendBufferPacket));
				// start new shift
				shift_start = i - shift;
				shift++;
			}
		}
	}

	if(shift_start != SIZE_MAX)
	{
		// do final shift
		if(shift_start + shift < send_buffer->packets_count)
		{
			memmove(send_buffer->packets + shift_start,
					send_buffer->packets + shift_start + shift,
					(send_buffer->packets_count - (shift_start + shift)) * sizeof(ChiakiRudpSendBufferPacket));
		}
		send_buffer->packets_count -= shift;
	}

	CHIAKI_LOGV(send_buffer->log, "Acked seq num %#lx from Rudp Send Buffer", (unsigned long)seq_num);

	chiaki_mutex_unlock(&send_buffer->mutex);
	return err;
}

static void rudp_send_buffer_resend(ChiakiRudpSendBuffer *send_buffer);

static bool rudp_send_buffer_check_pred_packets(void *user)
{
	ChiakiRudpSendBuffer *send_buffer = user;
	return send_buffer->should_stop;
}

static bool rudp_send_buffer_check_pred_no_packets(void *user)
{
	ChiakiRudpSendBuffer *send_buffer = user;
	return send_buffer->should_stop || send_buffer->packets_count;
}

static void *rudp_send_buffer_thread_func(void *user)
{
	ChiakiRudpSendBuffer *send_buffer = user;
	chiaki_thread_set_affinity(CHIAKI_THREAD_NAME_RUDP_SEND);

	ChiakiErrorCode err = chiaki_mutex_lock(&send_buffer->mutex);
	if(err != CHIAKI_ERR_SUCCESS)
		return NULL;

	while(true)
	{
		if(send_buffer->packets_count) // if there are packets, wait with timeout
			err = chiaki_cond_timedwait_pred(&send_buffer->cond, &send_buffer->mutex, RUDP_DATA_RESEND_WAKEUP_TIMEOUT_MS, rudp_send_buffer_check_pred_packets, send_buffer);
		else // if not, wait without timeout, but also wakeup if packets become available
			err = chiaki_cond_wait_pred(&send_buffer->cond, &send_buffer->mutex, rudp_send_buffer_check_pred_no_packets, send_buffer);

		if(err != CHIAKI_ERR_SUCCESS && err != CHIAKI_ERR_TIMEOUT)
			break;

		if(send_buffer->should_stop)
			break;

		rudp_send_buffer_resend(send_buffer);
	}

	chiaki_mutex_unlock(&send_buffer->mutex);

	return NULL;
}

/**
 * Remove the packet at index i and free its buffer. Must be called with the mutex held.
 */
static void rudp_send_buffer_remove_locked(ChiakiRudpSendBuffer *send_buffer, size_t i)
{
	free(send_buffer->packets[i].buf);
	if(i + 1 < send_buffer->packets_count)
	{
		memmove(send_buffer->packets + i,
				send_buffer->packets + i + 1,
				(send_buffer->packets_count - (i + 1)) * sizeof(ChiakiRudpSendBufferPacket));
	}
	send_buffer->packets_count--;
}

/**
 * Called from the send buffer thread with the mutex held.
 */
static void rudp_send_buffer_resend(ChiakiRudpSendBuffer *send_buffer)
{
	if(!send_buffer->rudp)
		return;

	uint64_t now = chiaki_time_now_monotonic_ms();

	size_t i = 0;
	while(i < send_buffer->packets_count)
	{
		ChiakiRudpSendBufferPacket *packet = &send_buffer->packets[i];
		if(now - packet->last_send_ms > RUDP_DATA_RESEND_TIMEOUT_MS)
		{
			if(packet->tries >= RUDP_DATA_RESEND_TRIES_MAX)
			{
				CHIAKI_LOGI(send_buffer->log, "Hit max retries of %d tries giving up on packet with seqnum %#lx", RUDP_DATA_RESEND_TRIES_MAX, (unsigned long)packet->seq_num);
				// remove while still holding the lock, the next packet moves into slot i
				rudp_send_buffer_remove_locked(send_buffer, i);
				continue;
			}
			uint16_t packet_type_be = 0;
			if(packet->buf_size >= 8)
				memcpy(&packet_type_be, packet->buf + 6, sizeof(packet_type_be));
			RudpPacketType packet_type = (RudpPacketType)ntohs(packet_type_be);
			const char *packet_type_str = chiaki_rudp_packet_type_str(packet_type);
			if(packet_type_str)
				CHIAKI_LOGI(send_buffer->log, "rudp Send Buffer re-sending packet with seqnum %#lx and type %s, tries: %llu", (unsigned long)packet->seq_num, packet_type_str, (unsigned long long)packet->tries);
			else
				CHIAKI_LOGI(send_buffer->log, "rudp Send Buffer re-sending packet with seqnum %#lx and type Undefined packet type 0x%04x, tries: %llu", (unsigned long)packet->seq_num, (unsigned int)packet_type, (unsigned long long)packet->tries);
			packet->last_send_ms = now;
			chiaki_rudp_send_raw(send_buffer->rudp, packet->buf, packet->buf_size);
			packet->tries++;
		}
		i++;
	}
}

#endif