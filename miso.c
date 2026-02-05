//Hello there!
#include "miso.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <fcntl.h>

//RESERVED IF YOU TOUCH THIS IM BITING YOU
static int _miso_server_init_ip4(miso_server_t *server, enum __socket_type sock, enum miso_block_type block)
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
        //No fd close we cant go to fail;
        server->server_fd = -1;
        server->last_errno = errno;
        server->error = MISO_ERR_SOCK;
        return -1;
    }

    int yes = 1;
    int sock_opt_return = setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    if (sock_opt_return < 0) {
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
        default: break;; //Yeha we dont take action lol :p
    }

    server->server_fd = fd;

    int bind_ret = bind(fd, (struct sockaddr*)&server->addr.addr, server->addr.addrlen);
    if (bind_ret < 0) {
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

int miso_addr_crt_ip4(const char *ip, uint16_t port, miso_addr_t *addr)
{
    memset(addr, 0, sizeof(*addr));
    struct sockaddr_in *addr_in = (struct sockaddr_in*)&addr->addr;
    addr->ip_type = IPv4;
    addr->addrlen = sizeof(struct sockaddr_in);
    addr_in->sin_family = AF_INET; //ipv4 tcp
    addr_in->sin_port = htons(port);
    if (inet_pton(AF_INET, ip, &addr_in->sin_addr) != 1) return -1;
    return 0;
}

static inline int _miso_server_init_ip4_tcp(miso_server_t *server, enum miso_block_type non_block)
{
    int ret = _miso_server_init_ip4(server, SOCK_STREAM, non_block);
    server->type = TCP;
    return ret;
}

static inline int _miso_server_init_ip4_udp(miso_server_t *server, enum miso_block_type non_block)
{
    int ret = _miso_server_init_ip4(server, SOCK_DGRAM, non_block);
    server->type = UDP;
    return ret;
}

int miso_server_crt_ip4(const char *ip, uint16_t port, enum miso_block_type non_block, enum miso_server_type type, miso_server_t *out)
{
    miso_server_t server = {0};

    int addr_crt_ret = miso_addr_crt_ip4(ip, port, &server.addr);
    if (addr_crt_ret < 0) {
        server.error = MISO_ERR_ADDR;
        goto fail;
    }

    server.init_flags |= MISO_INIT_ADDR;


    int srv_init_ret = -1;
    switch (type) {
        case TCP:
            srv_init_ret = _miso_server_init_ip4_tcp(&server, non_block);
            break;;
        case UDP:
            srv_init_ret = _miso_server_init_ip4_udp(&server, non_block);
            break;;
        default: break;;
    }

    if (srv_init_ret < 0)
        goto fail;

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

int miso_server_accept(miso_server_t *server, accept_f_t func, void* out, size_t outlen)
{
    if (!server || server->server_fd < 0) return -1;

    struct sockaddr_in addr = {0};
    socklen_t addrlen = sizeof(addr);

    int client_fd = accept(server->server_fd, (struct sockaddr*)&addr, &addrlen);
    if (client_fd < 0) {
        // server->error = MISO_ERR_ACCEPT;
        server->last_errno = errno;
        return -1;
    }

    int n = func(&addr, client_fd, out, outlen);
    return n; // return bytes received or whatever func returns
}
//This is an easter egg

