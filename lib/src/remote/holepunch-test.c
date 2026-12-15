#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include <chiaki/remote/holepunch.h>
#include "../utils.h"

// ================================================================================================
// ================================================================================================
// ================================================================================================
int main(int argc, char **argv)
{
    printf("libchiaki UDP Holepunching Test\n");

    int ret = 1;
    // allocated from the token file, otherwise points to argv
    char *oauth_token_alloc = NULL;
    const char *oauth_token = NULL;
    FILE *token_file = fopen("/tmp/token.txt", "r");
    if (token_file != NULL)
    {
        char token_buf[4096];
        size_t token_len = fread(token_buf, 1, sizeof(token_buf), token_file);
        if (token_len == sizeof(token_buf))
            fprintf(stderr, "!! Token file is too long, token is truncated to %zu bytes\n", token_len);
        // strip trailing newlines / whitespace
        while (token_len > 0 && (token_buf[token_len - 1] == '\n' || token_buf[token_len - 1] == '\r'
            || token_buf[token_len - 1] == ' ' || token_buf[token_len - 1] == '\t'))
            token_len--;
        if (token_len > 0)
        {
            oauth_token_alloc = calloc(1, token_len + 1);
            if(!oauth_token_alloc)
            {
                fclose(token_file);
                return 1;
            }
            memcpy(oauth_token_alloc, token_buf, token_len);
            oauth_token_alloc[token_len] = '\0';
            oauth_token = oauth_token_alloc;
        }
        fclose(token_file);
    }
    if (oauth_token == NULL)
    {
        if (argc == 2)
            oauth_token = argv[1];
        else
        {
            fprintf(stderr, "Usage: %s <oauth_token>\n", argv[0]);
            return 1;
        }
    }
    printf("Using OAuth token: %s\n", oauth_token);

    ChiakiLog log;
    chiaki_log_init(&log, CHIAKI_LOG_ALL, chiaki_log_cb_print, NULL);

    // List available devices
    ChiakiHolepunchDeviceInfo *device_info_ps5 = NULL;
    size_t num_devices_ps5 = 0;
    ChiakiHolepunchSession session = NULL;

    ChiakiErrorCode err = chiaki_holepunch_list_devices(oauth_token, CHIAKI_HOLEPUNCH_CONSOLE_TYPE_PS5, &device_info_ps5, &num_devices_ps5, &log);
    if (err != CHIAKI_ERR_SUCCESS)
    {
        fprintf(stderr, "!! Failed to get PS5 devices\n");
        goto cleanup;
    }
    printf(">> Found %zu devices\n", num_devices_ps5);
    for (size_t i = 0; i < num_devices_ps5; i++)
    {
        ChiakiHolepunchDeviceInfo dev = device_info_ps5[i];
        char duid_str[sizeof(dev.device_uid) * 2 + 1];
        format_hex(duid_str, sizeof(duid_str), dev.device_uid, sizeof(dev.device_uid));
        printf(
            "%s %s (%s) rp_enabled=%s\n",
            dev.type == CHIAKI_HOLEPUNCH_CONSOLE_TYPE_PS5 ? "PS5" : "PS4",
            dev.device_name, duid_str, dev.remoteplay_enabled ? "true" : "false");
    }
    // Pick device
    uint8_t device_uid[32];
    ChiakiHolepunchConsoleType console_type;
    if (num_devices_ps5 > 0)
    {
        memcpy(device_uid, device_info_ps5[0].device_uid, sizeof(device_uid));
        console_type = CHIAKI_HOLEPUNCH_CONSOLE_TYPE_PS5;
        printf(">> Using PS5 device %s for session\n", device_info_ps5[0].device_name);
    }
    else
    {
        fprintf(stderr, "!! No devices found\n");
        goto cleanup;
    }

    session = chiaki_holepunch_session_init(oauth_token, &log);
    if (!session)
    {
        fprintf(stderr, "!! Failed to initialize session\n");
        goto cleanup;
    }
    printf(">> Initialized session\n");

    err = chiaki_holepunch_session_create(session);
    if (err != CHIAKI_ERR_SUCCESS)
    {
        fprintf(stderr, "!! Failed to create session\n");
        goto cleanup;
    }
    printf(">> Created session\n");

    err = holepunch_session_create_offer(session);
    if (err != CHIAKI_ERR_SUCCESS)
    {
        fprintf(stderr, "!! Failed to create offer msg for ctrl connection\n");
        goto cleanup;
    }
    printf(">> Created offer msg for ctrl connection\n");
    err = chiaki_holepunch_session_start(session, device_uid, console_type);
    if (err != CHIAKI_ERR_SUCCESS)
    {
        fprintf(stderr, "!! Failed to start session\n");
        goto cleanup;
    }
    printf(">> Started session\n");

    err = chiaki_holepunch_session_punch_hole(session, CHIAKI_HOLEPUNCH_PORT_TYPE_CTRL);
    if (err != CHIAKI_ERR_SUCCESS)
    {
        fprintf(stderr, "!! Failed to punch hole for control connection.\n");
        goto cleanup;
    }
    printf(">> Punched hole for control connection!\n");
    {
        int32_t allocation_increment = -1;
        bool random_allocation = false;
        if (!chiaki_holepunch_session_get_stun_allocation(session, &allocation_increment, &random_allocation))
        {
            fprintf(stderr, "!! Unable to query STUN allocation data\n");
            goto cleanup;
        }
        printf("STUN port allocation: increment=%d random_allocation=%s\n",
               allocation_increment, random_allocation ? "true" : "false");
        // -1 means the STUN test did not run; a negative increment can be a valid result
        if (allocation_increment == -1)
        {
            fprintf(stderr, "!! STUN port allocation test did not succeed.\n");
            goto cleanup;
        }
    }

    printf(">> Successfully punched holes for all neccessary connections!\n");
    ret = 0;

cleanup:
    if (session)
        chiaki_holepunch_session_fini(session);
    chiaki_holepunch_free_device_list(&device_info_ps5);
    free(oauth_token_alloc);

    return ret;
}
