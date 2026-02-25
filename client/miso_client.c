#include "../miso.h"
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>

#define MISO_INTERNAL_ALLOW_USAGE
#include "../miso_internal.h"

int miso_client_sock(miso_client_t *client, enum __socket_type sock, enum miso_block_type block)
{
    if (!(client->init_flags & MISO_INIT_ADDR)) { 
        client->error = MISO_ERR_MISSING_ADDR;
        return -1;
    }

    if (client->init_flags & MISO_INIT_SERVER) { 
        client->error = MISO_ERR_ALREADY_INITIALIZED_SERVER;
        return -1;
    }
    int fd = socket(client->addr.addr.ss_family, sock, 0);
    if (fd < 0) {
        client->fd = -1;
        client->last_errno = errno;
        client->error = MISO_ERR_SOCK;
        return -1;
    }

    int yes = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes) < 0) {
        client->error = MISO_ERR_SOCKOPT;
        goto FAIL;
    }

    if (_miso_set_blocking(fd, block, &client->error) < 0) goto FAIL;

    client->fd = fd;
    return fd;

FAIL:
    client->fd = -1;
    client->last_errno = errno;
    close(fd);
    return -1;
}

int miso_client_connect(miso_client_t *client, enum miso_block_type block)
{
    if (!client) return -1;

    if (connect(client->fd, (struct sockaddr*)&client->addr.addr, client->addr.addrlen) < 0) {
        close(client->fd);
        client->error = MISO_ERR;
        client->last_errno = errno;
        return -1;
    }
    return 0;
}

int miso_client_create(const char *ip, uint8_t port, miso_client_t *conn)
{
    return 0;
} //TODO;
