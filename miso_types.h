#ifndef MISO_TYPES_H
#define MISO_TYPES_H

#include <stdint.h>
#include "arpa/inet.h"
#include <sys/socket.h>
#include <sys/epoll.h>

enum miso_ip_type {
    IPv4 = 1 << 0,
    IPv6 = 1 << 1,
};

enum miso_server_type {
    TCP = 1,
    UDP = 1 << 1,
    QUIC = 1 << 2
};

enum miso_block_type {
    MISO_BLOCK_AUTO = 0,
    MISO_BLOCK_ON,
    MISO_BLOCK_OFF,
};

//Please just append, not put on midle, i know its enum and most of the time dont effects
//But backward compability!
typedef enum miso_error {
    MISO_OK = 0,
    MISO_ERR,
    MISO_ERR_ALREADY_IN_USE,
    MISO_ERR_BUSY,
    MISO_ERR_SOCK,
    MISO_ERR_BIND,
    MISO_ERR_SOCKOPT,
    MISO_ERR_ADDR,
    MISO_ERR_ALREADY_INITIALIZED_SERVER,
    MISO_ERR_MISSING_ADDR,
    MISO_ERR_SERVER,
    MISO_ERR_INVALID_BACKLOG,
    MISO_ERR_SERVER_NOT_INITIALIZED,
    MISO_ERR_INVALID_SERVER_FD,
    MISO_ERR_LISTEN,
    MISO_ERR_FCNTL_FLAG_GET,
    MISO_ERR_FCNTL_FLAG_SET,
    MISO_ERR_ACCEPT,
} miso_error_t;

enum miso_local_init_flags {
    MISO_INIT_ADDR = 1,
    MISO_INIT_SERVER = 1 << 1,
    MISO_INIT_LISTEN = 1 << 2,
};

enum miso_local_status_flags {
    MISO_CLOSED = 1,
    MISO_SHUTTING_DOWN = 1 << 1,
    MISO_RUNNING = 1 << 2
};

typedef struct miso_addr {
    enum miso_ip_type ip_type;
    struct sockaddr_storage addr;
    socklen_t addrlen;
} miso_addr_t;

typedef struct miso_server {
    miso_addr_t addr;
    int server_fd;
    int last_errno;
    uint8_t init_flags;
    miso_error_t error;
    enum miso_server_type type;
} miso_server_t;

typedef struct miso_conn {
    int fd;
    struct sockaddr_storage addr;
    socklen_t addrlen;
    enum miso_local_status_flags status;

    uint8_t *rbuff;
    size_t rbuf_cap, rbuf_len;

    uint8_t *wbuf;
    size_t wbuf_cap, wbuf_len;

    void *userdata;
} miso_conn_t;

typedef struct miso_epoll {
    int max_events;
    int fd;
    struct epoll_event *events;
} miso_epoll_t;

#endif
