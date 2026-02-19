#ifndef MISO_BACKWARD_H
#define MISO_BACKWARD_H

#include "miso.h"

//backward compability
static inline int miso_addr_crt_ip4(const char *ip, uint16_t port, miso_addr_t *addr)
{
    return miso_addr_crt(ip, port, addr, 0);
}

//backward compability
static inline int miso_addr_crt_ip6(const char *ip, uint16_t port, miso_addr_t *addr)
{
    return miso_addr_crt(ip, port, addr, 1);
}

#endif
