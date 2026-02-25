#include "../miso.h"
#include <errno.h>
#include <unistd.h>
#include <string.h>

#define MISO_INTERNAL_ALLOW_USAGE
#include "../miso_internal.h"
#include "../miso_backward.h"

int miso_server_sock(miso_server_t *server, enum __socket_type sock, enum miso_block_type block)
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

    if (_miso_set_blocking(fd, block, &server->error) < 0) goto FAIL;

    server->server_fd = fd;
    return fd;

FAIL:
    server->server_fd = -1;
    server->last_errno = errno;
    close(fd);
    return -1;
}

int miso_server_bind(miso_server_t *server, int fd)
{
    if (bind(fd, (struct sockaddr*)&server->addr.addr, server->addr.addrlen) < 0) {
        server->error = errno == EADDRINUSE ? MISO_ERR_ALREADY_IN_USE : MISO_ERR_BIND;
        return -1;
    }
    return 0;
}

int _miso_server_init(miso_server_t *server, enum __socket_type sock, enum miso_block_type block)
{
    server->error = MISO_OK;
    int fd = miso_server_sock(server, sock, block);
    if (fd < 0)
        goto FAIL;

    if (miso_server_bind(server, fd) < 0) goto FAIL;

    server->init_flags |= MISO_INIT_SERVER;
    return 0;

FAIL:
    server->server_fd = -1;
    server->last_errno = errno;
    close(fd);
    return -1;
}

int _miso_server_init_ip6(miso_server_t *server, enum __socket_type sock, enum miso_block_type block, int onlyipv6)
{
    server->error = MISO_OK;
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

int _miso_server_gen(miso_server_t *server, enum miso_block_type non_block, enum miso_protocol_type type, int only_ipv6)
{
    int ret = server->addr.ip_type == IPv4 ?
        _miso_server_init(server, type == UDP ? SOCK_DGRAM : SOCK_STREAM, non_block) :
        _miso_server_init_ip6(server, type == UDP ? SOCK_DGRAM : SOCK_STREAM, non_block, only_ipv6);
    server->type = type;
    return ret;
}

int miso_server_crt_ip4(const char *ip, uint16_t port, enum miso_block_type non_block, enum miso_protocol_type type, miso_server_t *out)
{
    miso_server_t server = {0};
    server.error = MISO_OK;

    if (miso_addr_crt_ip4(ip, port, &server.addr) < 0) {
        server.error = MISO_ERR_ADDR;
        goto fail;
    }

    server.init_flags |= MISO_INIT_ADDR;

    int srv_init_ret = -1;
    switch (type) {
        case TCP: srv_init_ret = _miso_server_gen(&server, non_block, TCP, 0); break;;
        case UDP: srv_init_ret = _miso_server_gen(&server, non_block, UDP, 0); break;;
        default: break;;
    }

    if (srv_init_ret < 0) goto fail;

    *out = server;
    return 0;

fail:
    *out = server;
    return -1;
}

int miso_server_crt_ip6(const char *ip, uint16_t port, enum miso_block_type non_block, enum miso_protocol_type type, miso_server_t *out)
{
    miso_server_t server = {0};
    server.error = MISO_OK;

    if (miso_addr_crt_ip6(ip, port, &server.addr) < 0) {
        server.error = MISO_ERR_ADDR;
        goto fail;
    }

    server.init_flags |= MISO_INIT_ADDR;

    int srv_init_ret = -1;
    switch (type) {
        case TCP: srv_init_ret = _miso_server_gen(&server, non_block, TCP, 0); break;;
        case UDP: srv_init_ret = _miso_server_gen(&server, non_block, UDP, 0); break;;
        default: break;;
    }

    if (srv_init_ret < 0) goto fail;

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
    if (server->type != TCP) server->error = MISO_ERR;
    else if (backlog < 1) server->error = MISO_ERR_INVALID_BACKLOG;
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
    server->init_flags |= MISO_INIT_LISTEN;
    return 0;
}

int miso_server_accept(miso_server_t *server, miso_conn_t *out, enum miso_block_type block)
{
    if (!server || server->server_fd < 0) return -1;
    server->error = MISO_OK;
    if (!out || server->type != TCP) {
        server->error = MISO_ERR;
        return -1;
    }
    struct sockaddr_storage client_addr;
    socklen_t addrlen = sizeof(client_addr);

    int fd = accept(server->server_fd, (struct sockaddr*)&client_addr, &addrlen);
    if (fd < 0) {
        server->error = MISO_ERR_ACCEPT;
        server->last_errno = errno;
        return -1;
    }

    if (_miso_set_blocking(fd, block, &server->error) < 0) {
        server->last_errno = errno;
        close(fd);
        return -1;
    }

    miso_conn_t conn = {0};
    conn.fd = fd;
    conn.addrlen = addrlen;
    memcpy(&conn.addr, &client_addr, addrlen);
    conn.status |= MISO_RUNNING;

    *out = conn;
    return 0;
}
