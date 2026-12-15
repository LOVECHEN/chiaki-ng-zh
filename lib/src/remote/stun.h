#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <inttypes.h>

#ifdef _WIN32
#include <ws2tcpip.h>
#else
#include <unistd.h>
#include <sys/socket.h>
#include <netdb.h>
#include <arpa/inet.h>
#endif

#include <chiaki/log.h>
#include <chiaki/sock.h>
#include <chiaki/random.h>

#define STUN_REPLY_TIMEOUT_SEC 5

#define STUN_HEADER_SIZE 20
#define STUN_MSG_TYPE_BINDING_REQUEST 0x0001
#define STUN_MSG_TYPE_BINDING_RESPONSE 0x0101
#define STUN_MAGIC_COOKIE 0x2112A442UL
#define STUN_TRANSACTION_ID_LENGTH 12
#define STUN_ATTRIB_MAPPED_ADDRESS 0x0001
#define STUN_ATTRIB_XOR_MAPPED_ADDRESS 0x0020
#define STUN_MAPPED_ADDR_FAMILY_IPV4 0x01
#define STUN_MAPPED_ADDR_FAMILY_IPV6 0x02
#define STUN_ALLOCATION_TEST_RESPONSES 4


typedef struct stun_server_t {
    char* host;
    uint16_t port;
} StunServer;

// Never modified, callers shuffle a copy (see stun_shuffle_servers)
static StunServer STUN_SERVERS[] = {
    {"stun.moonlight-stream.org", 3478},
    {"stun.l.google.com", 19302},
    {"stun.l.google.com", 19305},
    {"stun1.l.google.com", 19302},
    {"stun1.l.google.com", 19305},
    {"stun2.l.google.com", 19302},
    {"stun2.l.google.com", 19305},
    {"stun3.l.google.com", 19302},
    {"stun3.l.google.com", 19305},
    {"stun4.l.google.com", 19302},
    {"stun4.l.google.com", 19305}
};
#define STUN_SERVERS_COUNT (sizeof(STUN_SERVERS) / sizeof(STUN_SERVERS[0]))

static bool stun_get_external_address_from_server(ChiakiLog *log, StunServer *server, char *address, uint16_t *port, chiaki_socket_t *sock);

/**
 * Copies the built-in STUN servers to out and shuffles all of them except for the
 * first one (the Moonlight server, which is always tried first).
 *
 * @param[out] out Array of at least STUN_SERVERS_COUNT entries
 */
static void stun_shuffle_servers(StunServer *out)
{
    memcpy(out, STUN_SERVERS, sizeof(STUN_SERVERS));
    // Fisher-Yates over the indices 1..n-1
    for (size_t i = STUN_SERVERS_COUNT - 1; i > 1; i--)
    {
        size_t j = 1 + (size_t)(chiaki_random_32() % (uint32_t)i);
        StunServer temp = out[i];
        out[i] = out[j];
        out[j] = temp;
    }
}

/**
 * Get external address and port using STUN.
 *
 * This will try multiple STUN servers, preferring the STUN server of the Moonlight
 * project, and if that fails, trying other STUN servers in random order.
 *
 * @param log Log context
 * @param[out] address Buffer to store address in
 * @param[out] port Buffer to store port in
 * @return true if successful, false otherwise
 */
static bool stun_get_external_address(ChiakiLog *log, char *address, uint16_t *port, StunServer *passed_servers, size_t num_passed_servers, chiaki_socket_t *sock)
{
    // Try servers preferred by user (i.e., known to be online)
    for (size_t i = 0; i < num_passed_servers; i++)
    {
        if(CHIAKI_SOCKET_IS_INVALID(*sock))
            return false;
        if (stun_get_external_address_from_server(log, &passed_servers[i], address, port, sock))
            return true;
        CHIAKI_LOGW(log, "Failed to get external address from %s:%d, retrying with another STUN server...", passed_servers[i].host, passed_servers[i].port);
    }
    // Shuffle order of servers other than moonlight server
    StunServer servers[STUN_SERVERS_COUNT];
    stun_shuffle_servers(servers);
    // Try other servers
    for (size_t i = 0; i < STUN_SERVERS_COUNT; i++) {
        if(CHIAKI_SOCKET_IS_INVALID(*sock))
            return false;
        if (stun_get_external_address_from_server(log, &servers[i], address, port, sock)) {
            return true;
        }
        CHIAKI_LOGW(log, "Failed to get external address from %s:%d, retrying with another STUN server...", servers[i].host, servers[i].port);
    }
    CHIAKI_LOGE(log, "Failed to get external address from any STUN server.");
    return false;
}

/**
 * Queries the given servers in order, each successful response fills the next free slot
 * (port == 0) of ports/addrs. Stops when all slots are filled or the socket became invalid.
 */
static void stun_try_servers(ChiakiLog *log, StunServer *servers, size_t num_servers,
    uint16_t ports[STUN_ALLOCATION_TEST_RESPONSES], char addrs[STUN_ALLOCATION_TEST_RESPONSES][INET6_ADDRSTRLEN], chiaki_socket_t *sock)
{
    for (size_t i = 0; i < num_servers; i++)
    {
        size_t slot = 0;
        while (slot < STUN_ALLOCATION_TEST_RESPONSES && ports[slot] != 0)
            slot++;
        if (slot >= STUN_ALLOCATION_TEST_RESPONSES)
            break;
        if(CHIAKI_SOCKET_IS_INVALID(*sock))
            break;
        if (stun_get_external_address_from_server(log, &servers[i], addrs[slot], &ports[slot], sock))
        {
            CHIAKI_LOGV(log, "Got response from STUN server %s:%d", servers[i].host, servers[i].port);
            if (slot == STUN_ALLOCATION_TEST_RESPONSES - 1)
                break;
        }
        else
            CHIAKI_LOGW(log, "Failed to get external address from %s:%d, retrying with another STUN server...", servers[i].host, servers[i].port);
    }
}

/**
 * 判断地址是否为私网地址：IPv4 RFC1918（10/8、172.16/12、192.168/16）或 IPv6 ULA（fc00::/7）
 * 按前缀比较（原实现 strncmp 长度多 1，把结尾 NUL 也算进去，导致永远不匹配）
 */
static bool stun_addr_is_private(const char *addr)
{
    if(strchr(addr, '.'))
    {
        if(strncmp(addr, "10.", 3) == 0 || strncmp(addr, "192.168.", 8) == 0)
            return true;
        if(strncmp(addr, "172.", 4) == 0)
        {
            char *end = NULL;
            long second = strtol(addr + 4, &end, 10);
            return end != addr + 4 && *end == '.' && second >= 16 && second <= 31;
        }
        return false;
    }
    return (addr[0] == 'f' || addr[0] == 'F') && (addr[1] == 'c' || addr[1] == 'C' || addr[1] == 'd' || addr[1] == 'D');
}

/**
 * 由按顺序得到的（最多 4 个）STUN 响应计算外部地址、端口和 NAT 端口分配增量（纯计算，无网络 I/O）
 *
 * ports[i] 为 0 表示第 i 次及之后没有响应。
 * @return 至少有 1 个响应时为 true
 */
static bool stun_calc_allocation(ChiakiLog *log, const uint16_t ports[STUN_ALLOCATION_TEST_RESPONSES],
    const char addrs[STUN_ALLOCATION_TEST_RESPONSES][INET6_ADDRSTRLEN],
    char *address, uint16_t *port, int32_t *allocation_increment, bool *random_allocation)
{
    // 第 i、j 次响应同一外部地址时：增量 = (port_j - port_i) / (j - i)；请求按顺序串行发送
    const uint16_t port1 = ports[0];
    const uint16_t port2 = ports[1];
    const uint16_t port3 = ports[2];
    const uint16_t port4 = ports[3];
    const char *addr1 = addrs[0];
    const char *addr2 = addrs[1];
    const char *addr3 = addrs[2];
    const char *addr4 = addrs[3];

    // No servers returned
    if(port1 == 0)
    {
        CHIAKI_LOGE(log, "Failed to get external address from any STUN server.");
        return false;
    }
    // 1 server returned
    else if(port2 == 0)
    {
        CHIAKI_LOGW(log, "Only 1 STUN server responded for packet allocation calculation.");
        CHIAKI_LOGW(log, "Couldn't determine packet allocation because not enough STUN servers responded.");
        memcpy(address, addr1, sizeof(addrs[0]));
        *port = port1;
        *allocation_increment = 0;
    }
    // 2 servers returned
    else if(port3 == 0)
    {
        memcpy(address, addr2, sizeof(addrs[1]));
        CHIAKI_LOGW(log, "Only 2 STUN servers responded for packet allocation calculation.");
        // address changed between requests use most recent one
        if(strcmp(addr1, addr2) != 0)
        {
            CHIAKI_LOGW(log, "Got different addresses between 2 responses, using 2nd one...");
            CHIAKI_LOGW(log, "Couldn't determine packet allocation because not enough STUN servers responded with the same address defaulting to 0.");
            *allocation_increment = 0;
        }
        else
        {
            *allocation_increment = port2 - port1;
        }
        *port = port2 + 2 * (*allocation_increment);
    }
    // 3 servers returned
    else if(port4 == 0)
    {
        CHIAKI_LOGW(log, "Only 3 STUN servers responded for packet allocation calculation.");
        memcpy(address, addr3, sizeof(addrs[2]));
        if(strcmp(addr1, addr2) != 0)
        {
            if(strcmp(addr1, addr3) == 0)
            {
                CHIAKI_LOGW(log, "Calculating packet allocation based on 2 responses with the same address");
                *allocation_increment = (port3 - port1) / 2;
            }
            else if(strcmp(addr2, addr3) == 0)
            {
                CHIAKI_LOGW(log, "Calculating packet allocation based on 2 responses with the same address");
                *allocation_increment = port3 - port2;
            }
            else
            {
                CHIAKI_LOGW(log, "Got 3 different addresses between 3 responses, using 3rd one...");
                CHIAKI_LOGW(log, "Couldn't determine packet allocation because not enough STUN servers responded with the same address.");
                *allocation_increment = 0;
            }
        }
        else
        {
            if(strcmp(addr1, addr3) != 0)
            {
                CHIAKI_LOGW(log, "Calculating packet allocation based on 2 responses with the same address");
                *allocation_increment = port2 - port1;
            }
            else
            {
                CHIAKI_LOGW(log, "Calculating packet allocation based on 3 responses with the same address");
                *allocation_increment = port2 - port1;
                int32_t allocation_increment1 = port3 - port2;
                if(allocation_increment1 != (*allocation_increment))
                {
                    *random_allocation = true;
                    if(*allocation_increment == 0)
                        *allocation_increment = allocation_increment1;
                    CHIAKI_LOGW(log, "Got different allocation increment calculations from different ports.\nIncrement0: %d, Increment1: %d", *allocation_increment, allocation_increment1);
                }
            }
        }
        *port = port3 + (*allocation_increment);
    }
    // all 4 servers returned
    else
    {
        memcpy(address, addr4, sizeof(addrs[3]));
        *port = port4;
        if(strcmp(addr1, addr2) != 0)
        {
            if((strcmp(addr1, addr3) == 0) || (strcmp(addr1, addr4) == 0))
            {
                if((strcmp(addr1, addr4) == 0))
                {
                    if(strcmp(addr1, addr3) == 0)
                    {
                        CHIAKI_LOGW(log, "Calculating packet allocation based on 3 responses with the same address");
                        *allocation_increment = port4 - port3;
                        int32_t allocation_increment1 = (port3 - port1) / 2;
                        if(allocation_increment1 != (*allocation_increment))
                        {
                            *random_allocation = true;
                            if(*allocation_increment == 0)
                                *allocation_increment = allocation_increment1;
                            CHIAKI_LOGW(log, "Got different allocation increment calculations from different ports.\nIncrement0: %d, Increment1: %d", *allocation_increment, allocation_increment1);
                        }
                    }
                    else
                    {
                        // 第 1、4 次同地址，跨 3 次请求
                        CHIAKI_LOGW(log, "Calculating packet allocation based on 2 responses with the same address");
                        *allocation_increment = (port4 - port1) / 3;
                    }
                }
                else
                {
                    CHIAKI_LOGW(log, "Calculating packet allocation based on 2 responses with the same address");
                    *allocation_increment = (port3 - port1) / 2;
                }
            }
            else
            {
                if((strcmp(addr2, addr3) == 0) || (strcmp(addr2, addr4) == 0))
                {
                    if((strcmp(addr2, addr4) == 0))
                    {
                        if(strcmp(addr2, addr3) == 0)
                        {
                            CHIAKI_LOGW(log, "Calculating packet allocation based on 3 responses with the same address");
                            *allocation_increment = port4 - port3;
                            int32_t allocation_increment1 = port3 - port2;
                            if(allocation_increment1 != (*allocation_increment))
                            {
                                *random_allocation = true;
                                if(*allocation_increment == 0)
                                    *allocation_increment = allocation_increment1;
                                CHIAKI_LOGW(log, "Got different allocation increment calculations from different ports.\nIncrement0: %d, Increment1: %d", *allocation_increment, allocation_increment1);
                            }
                        }
                        else
                        {
                            // 第 2、4 次同地址（第 1 次地址不同，不能参与计算）
                            CHIAKI_LOGW(log, "Calculating packet allocation based on 2 responses with the same address");
                            *allocation_increment = (port4 - port2) / 2;
                        }
                    }
                    else
                    {
                        // 第 2、3 次同地址（第 1 次地址不同，不能参与计算）
                        CHIAKI_LOGW(log, "Calculating packet allocation based on 2 responses with the same address");
                        *allocation_increment = port3 - port2;
                    }

                }
                else if (strcmp(addr3, addr4) == 0)
                {
                    CHIAKI_LOGW(log, "Calculating packet allocation based on 2 responses with the same address");
                    *allocation_increment = port4 - port3;
                }
                else
                {
                    CHIAKI_LOGW(log, "Got 4 different addresses between 4 responses, using 4th one...");
                    CHIAKI_LOGW(log, "Couldn't determine packet allocation because not enough STUN servers responded with the same address.");
                    *allocation_increment = 0;
                }
            }
        }
        else if(strcmp(addr2, addr3) != 0)
        {
            *allocation_increment = port2 - port1;
            if(strcmp(addr2, addr4) == 0)
            {
                CHIAKI_LOGW(log, "Calculating packet allocation based on 3 responses with the same address");
                int32_t allocation_increment1 = (port4 - port2) / 2;
                if(allocation_increment1 != (*allocation_increment))
                {
                    *random_allocation = true;
                    if(*allocation_increment == 0)
                        *allocation_increment = allocation_increment1;
                    CHIAKI_LOGW(log, "Got different allocation increment calculations from different ports.\nIncrement0: %d, Increment1: %d", *allocation_increment, allocation_increment1);
                }
            }
            else
            {
                CHIAKI_LOGW(log, "Calculating packet allocation based on 2 responses with the same address");
            }
        }
        else if(strcmp(addr3, addr4) != 0)
        {
            CHIAKI_LOGW(log, "Calculating packet allocation based on 3 responses with the same address");
            *allocation_increment = port2 - port1;
            int32_t allocation_increment1 = port3 - port2;
            if(allocation_increment1 != (*allocation_increment))
            {
                *random_allocation = true;
                if(*allocation_increment == 0)
                    *allocation_increment = allocation_increment1;
                CHIAKI_LOGW(log, "Got different allocation increment calculations from different ports.\nIncrement0: %d, Increment1: %d", *allocation_increment, allocation_increment1);
            }
        }
        else
        {
            CHIAKI_LOGI(log, "Calculating packet allocation based on 4 responses with the same address");
            // 有符号：递减分配时增量为负，下游 port_check 按有符号处理回绕
            int32_t increment0 = port2 - port1;
            int32_t increment1 = port3 - port2;
            int32_t increment2 = port4 - port3;
            if((increment0 == increment1) && (increment1 == increment2))
            {
                *allocation_increment = increment0;
                CHIAKI_LOGV(log, "Got 3 idential allocation increment calculations out of 3,\nIncrement %d", increment0);
            }
            else if (increment0 == increment1 || increment0 == increment2)
            {
                CHIAKI_LOGV(log, "Got 2 idential allocation increment calculations out of 3 from different ports.\nIncrement 0: %d, Increment 1: %d, Increment 2: %d", increment0, increment1, increment2);
                *allocation_increment = increment0;
            }
            else if(increment1 == increment2)
            {
                CHIAKI_LOGV(log, "Got 2 idential allocation increment calculations out of 3 from different ports.\nIncrement 0: %d, Increment 1: %d, Increment 2: %d", increment0, increment1, increment2);
                *allocation_increment = increment1;
            }
            else
            {
                *random_allocation = true;
                CHIAKI_LOGW(log, "Got different allocation increment calculations from different ports.\nIncrement 0: %d, Increment 1: %d, Increment 2: %d", increment0, increment1, increment2);
                if(increment0 != 0)
                    *allocation_increment = increment0;
                else
                    *allocation_increment = increment1;
            }
        }
    }

    return true;
}

/**
 * Get external address and port using STUN and determine the port allocation behavior of the NAT.
 *
 * This will try multiple STUN servers, preferring the STUN servers passed by the user, then the
 * STUN server of the Moonlight project, and if that fails, trying other STUN servers in random order.
 *
 * @param log Log context
 * @param[out] address Buffer to store address in
 * @param[out] port Buffer to store port in
 * @return true if successful, false otherwise
 */
static bool stun_port_allocation_test(ChiakiLog *log, char *address, uint16_t *port, int32_t *allocation_increment, bool *random_allocation, StunServer *passed_servers, size_t num_passed_servers, chiaki_socket_t *sock)
{
    // skip testing if outgoing port changes with same internal ip and port if send to same ip and different port bc that doesn't apply in our case (we will be using a different address anyway)
    uint16_t ports[STUN_ALLOCATION_TEST_RESPONSES] = {0};
    char addrs[STUN_ALLOCATION_TEST_RESPONSES][INET6_ADDRSTRLEN];
    memset(addrs, 0, sizeof(addrs));

    // Try servers preferred by user (i.e., known to be online)
    stun_try_servers(log, passed_servers, num_passed_servers, ports, addrs, sock);
    if(ports[STUN_ALLOCATION_TEST_RESPONSES - 1] == 0)
    {
        // Shuffle order of servers other than moonlight server
        StunServer servers[STUN_SERVERS_COUNT];
        stun_shuffle_servers(servers);
        // Try other servers
        stun_try_servers(log, servers, STUN_SERVERS_COUNT, ports, addrs, sock);
    }
    return stun_calc_allocation(log, ports, (const char (*)[INET6_ADDRSTRLEN])addrs, address, port, allocation_increment, random_allocation);
}

static bool stun_get_external_address_from_server(ChiakiLog *log, StunServer *server, char *address, uint16_t *port, chiaki_socket_t *sock)
{
    struct addrinfo* resolved;
    struct addrinfo hints;
    struct sockaddr* server_addr;
    socklen_t server_addr_len;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    char server_service[8];
    snprintf(server_service, sizeof(server_service), "%d", server->port);
    hints.ai_socktype = SOCK_DGRAM;
    int gai_err = getaddrinfo(server->host, server_service, &hints, &resolved);
    if (gai_err != 0) {
        CHIAKI_LOGE(log, "remote/stun.h: Failed to resolve STUN server '%s', error was %s", server->host, gai_strerror(gai_err));
        return false;
    }
    server_addr = resolved->ai_addr;
    server_addr_len = sizeof(struct sockaddr_in);

    // All multi-byte fields are accessed with memcpy, the buffers are not aligned for them
    uint16_t u16;
    uint32_t u32;
    uint8_t binding_req[STUN_HEADER_SIZE];
    memset(binding_req, 0, sizeof(binding_req));
    u16 = htons(STUN_MSG_TYPE_BINDING_REQUEST);
    memcpy(&binding_req[0], &u16, sizeof(u16));
    u16 = htons(0); // Length
    memcpy(&binding_req[2], &u16, sizeof(u16));
    u32 = htonl(STUN_MAGIC_COOKIE);
    memcpy(&binding_req[4], &u32, sizeof(u32));
    chiaki_random_bytes_crypt(&binding_req[8], STUN_TRANSACTION_ID_LENGTH);

    CHIAKI_SSIZET_TYPE sent = sendto(*sock, (CHIAKI_SOCKET_BUF_TYPE)binding_req, sizeof(binding_req), 0, server_addr, server_addr_len);
    if (sent != sizeof(binding_req)) {
        CHIAKI_LOGE(log, "remote/stun.h: Failed to send STUN request, error was " CHIAKI_SOCKET_ERROR_FMT, CHIAKI_SOCKET_ERROR_VALUE);
        if (!CHIAKI_SOCKET_IS_INVALID(*sock))
        {
            CHIAKI_SOCKET_CLOSE(*sock);
            *sock = CHIAKI_INVALID_SOCKET;
        }
        freeaddrinfo(resolved);
        return false;
    }
    freeaddrinfo(resolved);

#ifdef _WIN32
    int timeout = STUN_REPLY_TIMEOUT_SEC * 1000;
#else
    struct timeval timeout;
    timeout.tv_sec = STUN_REPLY_TIMEOUT_SEC;
    timeout.tv_usec = 0;
#endif
    if (setsockopt(*sock, SOL_SOCKET, SO_RCVTIMEO, (const CHIAKI_SOCKET_BUF_TYPE)&timeout, sizeof(timeout)) < 0) {
        CHIAKI_LOGE(log, "remote/stun.h: Failed to set socket timeout, error was " CHIAKI_SOCKET_ERROR_FMT, CHIAKI_SOCKET_ERROR_VALUE);
        if (!CHIAKI_SOCKET_IS_INVALID(*sock))
        {
            CHIAKI_SOCKET_CLOSE(*sock);
            *sock = CHIAKI_INVALID_SOCKET;
        }
        return false;
    }

    uint8_t binding_resp[256];
    CHIAKI_SSIZET_TYPE received = recvfrom(*sock, (CHIAKI_SOCKET_BUF_TYPE)binding_resp, sizeof(binding_resp), 0, NULL, NULL);
    if (received < 0) {
        CHIAKI_LOGE(log, "remote/stun.h: Failed to receive STUN response, error was " CHIAKI_SOCKET_ERROR_FMT, CHIAKI_SOCKET_ERROR_VALUE);
        return false;
    }

    if(received < STUN_HEADER_SIZE)
    {
        CHIAKI_LOGE(log, "remote/stun.h: Received message is too small");
        return false;
    }

    memcpy(&u16, &binding_resp[0], sizeof(u16));
    if (u16 != htons(STUN_MSG_TYPE_BINDING_RESPONSE)) {
        CHIAKI_LOGE(log, "remote/stun.h: Received STUN response with invalid message type");
        return false;
    }

    // Verify length stored in binding_resp[2] is correct
    memcpy(&u16, &binding_resp[2], sizeof(u16));
    size_t expected_size = ntohs(u16) + STUN_HEADER_SIZE;
    if ((size_t)received != expected_size) {
        CHIAKI_LOGE(log, "remote/stun.h: Received STUN response with invalid length: %zd received, %zu expected", received, expected_size);
        return false;
    }

    memcpy(&u32, &binding_resp[4], sizeof(u32));
    if (u32 != htonl(STUN_MAGIC_COOKIE)) {
        CHIAKI_LOGE(log, "remote/stun.h: Received STUN response with invalid magic cookie");
        return false;
    }

    if (memcmp(&binding_resp[8], &binding_req[8], STUN_TRANSACTION_ID_LENGTH) != 0) {
        CHIAKI_LOGE(log, "remote/stun.h: Received STUN response with invalid transaction ID");
        return false;
    }

    size_t response_pos = STUN_HEADER_SIZE;
    // Check we can read 4 bytes of attribute data
    while (response_pos + 4 <= (size_t)received)
    {
        memcpy(&u16, &binding_resp[response_pos], sizeof(u16));
        uint16_t attr_type = ntohs(u16);
        memcpy(&u16, &binding_resp[response_pos + 2], sizeof(u16));
        uint16_t attr_length = ntohs(u16);
        // check that the whole advertised message has been received
        if(attr_length > (size_t)received - response_pos - (sizeof(attr_type) + sizeof(attr_length)))
        {
            CHIAKI_LOGE(log, "remote/stun.h: Received STUN response with invalid data");
            return false;
        }
        if (attr_type != STUN_ATTRIB_MAPPED_ADDRESS && attr_type != STUN_ATTRIB_XOR_MAPPED_ADDRESS)
        {
            // attribute values are padded to a multiple of 4 bytes
            response_pos += sizeof(attr_type) + sizeof(attr_length) + (((size_t)attr_length + 3) & ~(size_t)3);
            continue;
        }

        if (attr_length < 8)
        {
            CHIAKI_LOGE(log, "remote/stun.h: Received STUN mapped address with invalid length %u", attr_length);
            return false;
        }
        bool xored = attr_type == STUN_ATTRIB_XOR_MAPPED_ADDRESS;
        uint8_t family = binding_resp[response_pos + 5];
        uint16_t raw_port;
        memcpy(&raw_port, &binding_resp[response_pos + 6], sizeof(raw_port));
        if (family == STUN_MAPPED_ADDR_FAMILY_IPV4) {
            if (attr_length != 8) {
                 CHIAKI_LOGE(log, "remote/stun.h: Received STUN_MAPPED_ADDR_FAMILY_IPV4 with invalid data!");
                 CHIAKI_LOGE(log, "remote/stun.h: Expected atribute length: 8. Received attribute length %u", attr_length);
                 return false;
            }
            uint32_t addr;
            memcpy(&addr, &binding_resp[response_pos + 8], sizeof(addr));
            if (xored) {
                uint16_t xored_port = raw_port ^ (uint16_t)(htonl(STUN_MAGIC_COOKIE));
                *port = ntohs(xored_port);
                addr ^= htonl(STUN_MAGIC_COOKIE);
            } else {
                *port = ntohs(raw_port);
            }
            inet_ntop(AF_INET, &addr, address, INET_ADDRSTRLEN);
        } else if (family == STUN_MAPPED_ADDR_FAMILY_IPV6) {
            if (attr_length != 20) {
                 CHIAKI_LOGE(log, "remote/stun.h: Received STUN_MAPPED_ADDR_FAMILY_IPV6 with invalid data!");
                 CHIAKI_LOGE(log, "remote/stun.h: Expected atribute length: 20. Received attribute length %u", attr_length);
                 return false;
            }
            if (xored) {
                uint16_t xored_port = raw_port ^ (uint16_t)(htonl(STUN_MAGIC_COOKIE));
                *port = ntohs(xored_port);

                // XOR address with concat(STUN_MAGIC_COOKIE, transaction_id)
                // NOTE: RFC5389 says we need to convert from network to host
                // endianness here, but this seems to be misleading, see
                // https://stackoverflow.com/a/40325004
                uint8_t xored_addr[16];
                for (int i = 0; i < 16; i++) {
                    xored_addr[i] = binding_resp[response_pos + 8 + i] ^ binding_req[4 + i];
                }
                inet_ntop(AF_INET6, &xored_addr, address, INET6_ADDRSTRLEN);
            } else {
                *port = ntohs(raw_port);
                inet_ntop(AF_INET6, &binding_resp[response_pos + 8], address, INET6_ADDRSTRLEN);
            }
        } else {
            CHIAKI_LOGE(log, "remote/stun.h: Received STUN response with invalid address family: %d", family);
            return false;
        }

        return true;
    }

    return false;
}
