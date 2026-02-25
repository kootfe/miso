#include "../../miso.h"
#include <sys/epoll.h>
#include <stdlib.h>

int miso_epoll_create(miso_epoll_t *ep, int max_events) 
{
    ep->fd = epoll_create1(0);
    if (ep->fd < 0) return -1;
    ep->events = calloc(max_events, sizeof(struct epoll_event));
    ep->max_events = max_events;
    return 0;
}
//TODO: do x

int miso_epoll_add(miso_epoll_t *ep, int fd, uint32_t events) 
{
    struct epoll_event ev = {0};
    ev.events = events;
    ev.data.fd = fd;
    return epoll_ctl(ep->fd, EPOLL_CTL_ADD, fd, &ev);
}
