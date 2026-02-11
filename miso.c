//Hello there!
#include "miso.h"
#include <errno.h>
#include <netinet/in.h>
#include <sys/epoll.h>
#include <string.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>

int miso_addr_crt_ip4(const char *ip, uint16_t port, miso_addr_t *addr)
{
    memset(addr, 0, sizeof(*addr));
    struct sockaddr_in *addr_in = (struct sockaddr_in*)&addr->addr;
    addr->ip_type = IPv4;
    addr->addrlen = sizeof(struct sockaddr_in);
    addr_in->sin_family = AF_INET;
    addr_in->sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &addr_in->sin_addr) != 1) return -1;
    return 0;
}

int miso_addr_crt_ip6(const char *ip, uint16_t port, miso_addr_t *addr)
{
    memset(addr, 0, sizeof(*addr));
    struct sockaddr_in6 *addr_in = (struct sockaddr_in6*)&addr->addr;
    addr->ip_type = IPv6;
    addr->addrlen = sizeof(struct sockaddr_in);
    addr_in->sin6_family = AF_INET6;
    addr_in->sin6_port = htons(port);
    if (inet_pton(AF_INET6, ip, &addr_in->sin6_addr) != 1) return -1;
    return 0;
}

static int _miso_server_init(miso_server_t *server, enum __socket_type sock, enum miso_block_type block)
{
    if (!(server->init_flags & MISO_INIT_ADDR)) { 
        server->error = MISO_ERR_MISSING_ADDR;
        return -1;
    }

    if (server->init_flags & MISO_INIT_SERVER) { 
        server->error = MISO_ERR_ALREADY_INITIALIZED_SERVER;
        return -1;
    }

    int fd = socket(server->addr.addr.ss_family, sock, 0);
    if (fd < 0) {
        server->server_fd = -1;
        server->last_errno = errno;
        server->error = MISO_ERR_SOCK;
        return -1;
    }

    int yes = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) < 0) {
        server->error = MISO_ERR_SOCKOPT;
        goto FAIL;
    }

    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        server->error = MISO_ERR_FCNTL_FLAG_GET;
        goto FAIL;
    }

    switch (block) {
        case MISO_BLOCK_OFF:
            if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
                server->error = MISO_ERR_FCNTL_FLAG_SET;
                goto FAIL;
            }
            break;;
        case MISO_BLOCK_ON:
            if (fcntl(fd, F_SETFL, flags & ~O_NONBLOCK) < 0) {
                server->error = MISO_ERR_FCNTL_FLAG_SET;
                goto FAIL;
            }
            break;;
        default: break;;
    }

    server->server_fd = fd;

    if (bind(fd, (struct sockaddr*)&server->addr.addr, server->addr.addrlen) < 0) {
        server->error = errno == EADDRINUSE ? MISO_ERR_ALREADY_IN_USE : MISO_ERR_BIND;
        server->last_errno = errno;
        close(fd);
        server->server_fd = -1;
        return -1;
    }

    server->init_flags |= MISO_INIT_SERVER;
    server->error = MISO_OK;
    return 0;

FAIL:
    server->server_fd = -1;
    server->last_errno = errno;
    close(fd);
    return -1;
}

static inline int _miso_server_init_ip6(miso_server_t *server, enum __socket_type sock, enum miso_block_type block, int onlyipv6)
{
    if (_miso_server_init(server, sock, block) < 0) {
        server->error = MISO_ERR;
        return -1;
    }

    int ret;
    int flag = onlyipv6 ? 1 : 0;
    ret = setsockopt(server->server_fd, IPPROTO_IPV6, IPV6_V6ONLY, &flag, sizeof(flag));
    if (ret < 0) server->error = MISO_ERR_SOCKOPT;
    return ret;
}

static inline int _miso_server_init_ip4_tcp(miso_server_t *server, enum miso_block_type non_block)
{
    int ret = _miso_server_init(server, SOCK_STREAM, non_block);
    server->type = TCP;
    return ret;
}

static inline int _miso_server_init_ip4_udp(miso_server_t *server, enum miso_block_type non_block)
{
    int ret = _miso_server_init(server, SOCK_DGRAM, non_block);
    server->type = UDP;
    return ret;
}

static inline int _miso_server_init_ip6_tcp(miso_server_t *server, enum miso_block_type non_block)
{
    int ret = _miso_server_init_ip6(server, SOCK_STREAM, non_block, 0);
    server->type = TCP;
    return ret;
}

static inline int _miso_server_init_ip6_udp(miso_server_t *server, enum miso_block_type non_block)
{
    int ret = _miso_server_init_ip6(server, SOCK_DGRAM, non_block, 0);
    server->type = UDP;
    return ret;
}

int miso_server_crt_ip4(const char *ip, uint16_t port, enum miso_block_type non_block, enum miso_server_type type, miso_server_t *out)
{
    miso_server_t server = {0};

    if (miso_addr_crt_ip4(ip, port, &server.addr) < 0) {
        server.error = MISO_ERR_ADDR;
        goto fail;
    }

    server.init_flags |= MISO_INIT_ADDR;

    int srv_init_ret = -1;
    switch (type) {
        case TCP: srv_init_ret = _miso_server_init_ip4_tcp(&server, non_block); break;;
        case UDP: srv_init_ret = _miso_server_init_ip4_udp(&server, non_block); break;;
        default: break;;
    }

    if (srv_init_ret < 0) goto fail;

    server.error = MISO_OK;
    server.last_errno = 0;
    *out = server;
    return 0;

fail:
    *out = server;
    return -1;
}

int miso_server_crt_ip6(const char *ip, uint16_t port, enum miso_block_type non_block, enum miso_server_type type, miso_server_t *out)
{
    miso_server_t server = {0};

    if (miso_addr_crt_ip6(ip, port, &server.addr) < 0) {
        server.error = MISO_ERR_ADDR;
        goto fail;
    }

    server.init_flags |= MISO_INIT_ADDR;

    int srv_init_ret = -1;
    switch (type) {
        case TCP: srv_init_ret = _miso_server_init_ip6_tcp(&server, non_block); break;;
        case UDP: srv_init_ret = _miso_server_init_ip6_udp(&server, non_block); break;;
        default: break;;
    }

    if (srv_init_ret < 0) goto fail;

    server.error = MISO_OK;
    server.last_errno = 0;
    *out = server;
    return 0;

fail:
    *out = server;
    return -1;
}

int miso_server_listen(miso_server_t *server, int backlog)
{
    if (!server) return -1;
    server->error = MISO_OK;

    if (backlog < 1) server->error = MISO_ERR_INVALID_BACKLOG;
    else if (!(server->init_flags & MISO_INIT_ADDR))  server->error = MISO_ERR_MISSING_ADDR;
    else if (!(server->init_flags & MISO_INIT_SERVER))  server->error = MISO_ERR_SERVER_NOT_INITIALIZED;
    else if (server->server_fd < 0) server->error = MISO_ERR_INVALID_SERVER_FD;
    if (server->error) return -1;

    int lst = listen(server->server_fd, backlog);
    if (lst < 0) {
        server->error = MISO_ERR_LISTEN;
        server->last_errno = errno;
        return -1;
    }
    server->last_errno = 0;
    server->init_flags |= MISO_INIT_LISTEN;
    return 0;
}

int miso_server_accept(miso_server_t *server, miso_conn_t *out, enum miso_block_type block)
{
    if (!server || server->server_fd < 0) return -1;
    if (!out || server->type != TCP) {
        server->error = MISO_ERR;
        return -1;
    }

    struct sockaddr_in addr = {0};
    socklen_t addrlen = sizeof(addr);

    int fd = accept(server->server_fd, (struct sockaddr*)&addr, &addrlen);
    if (fd < 0) {
        server->error = MISO_ERR_ACCEPT;
        server->last_errno = errno;
        return -1;
    }

    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) {
        server->error = MISO_ERR_FCNTL_FLAG_GET;
        server->last_errno = errno;
        close(fd);
        return -1;
    }

    switch (block) {
        case MISO_BLOCK_OFF:
            if (fcntl(fd, F_SETFL, flags | O_NONBLOCK) < 0) {
                server->error = MISO_ERR_FCNTL_FLAG_SET;
                server->last_errno = errno;
                close(fd);
                return -1;
            }
            break;;
        case MISO_BLOCK_ON:
            if (fcntl(fd, F_SETFL, flags & ~O_NONBLOCK) < 0) {
                server->error = MISO_ERR_FCNTL_FLAG_SET;
                server->last_errno = errno;
                close(fd);
                return -1;
            }
            break;;
        default: break;;
    }

    miso_conn_t conn = {0};
    conn.fd = fd;

    *out = conn;
    return 0;
}

int miso_epoll_create(miso_epoll_t *ep, int max_events) 
{
    ep->fd = epoll_create1(0);
    if (ep->fd < 0) return -1;
    ep->events = calloc(max_events, sizeof(struct epoll_event));
    ep->max_events = max_events;
    return 0;
}

int miso_epoll_add(miso_epoll_t *ep, int fd, uint32_t events) 
{
    struct epoll_event ev = {0};
    ev.events = events;
    ev.data.fd = fd;
    return epoll_ctl(ep->fd, EPOLL_CTL_ADD, fd, &ev);
}
