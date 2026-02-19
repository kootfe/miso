#include "../miso.h"
#include <string.h>

int miso_addr_crt(const char *ip, uint16_t port, miso_addr_t *addr, int ipv6)
{
    memset(addr, 0, sizeof(*addr));
    if (ipv6) {
        struct sockaddr_in6 *a6 = (struct sockaddr_in6*)&addr->addr;
        addr->ip_type = IPv6;
        addr->addrlen = sizeof(*a6);
        a6->sin6_family = AF_INET6;
        a6->sin6_port = htons(port);
        if (inet_pton(AF_INET6, ip, &a6->sin6_addr) != 1) return -1;
    } else {
        struct sockaddr_in *a4 = (struct sockaddr_in*)&addr->addr;
        addr->ip_type = IPv4;
        addr->addrlen = sizeof(*a4);
        a4->sin_family = AF_INET;
        a4->sin_port = htons(port);
        if (inet_pton(AF_INET, ip, &a4->sin_addr) != 1) return -1;
    }
    return 0;
}

