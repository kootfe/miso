//Miso Lib Rule. last_errno is never reset.
//error only reset on function start, not end.
#ifndef MISO_H
#define MISO_H

#include <stdint.h>
#include "arpa/inet.h"
#include <sys/socket.h>
#include <sys/epoll.h>

enum miso_ip_type {
    IPv4 = 1 << 0,
    IPv6 = 1 << 1,
};

enum miso_protocol_type {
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
    MISO_ERR_BUSY, MISO_ERR_SOCK,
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
    enum miso_protocol_type type;
    int is_heap;
} miso_server_t;

typedef struct miso_client {
    miso_addr_t addr;
    int fd;
    int last_errno;
    uint8_t init_flags;
    miso_error_t error;
    enum miso_protocol_type type;
} miso_client_t;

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

#define ip4(a) a //for old code compability
#define MISO_ADDR_ANY "0.0.0.0"

static inline const char *miso_errstr(miso_error_t error)
{
    switch (error) {
        case MISO_OK: return "Success";
        case MISO_ERR: return "Generic error or no special code for this error.";
        case MISO_ERR_ALREADY_IN_USE: return "Address or port already in use";
        case MISO_ERR_BUSY: return "Resource busy or locked";
        case MISO_ERR_SOCK: return "Failed to create socket";
        case MISO_ERR_BIND: return "Failed to bind socket to address";
        case MISO_ERR_SOCKOPT: return "Failed to set socket options";
        case MISO_ERR_ADDR: return "Invalid or malformed address";
        case MISO_ERR_ALREADY_INITIALIZED_SERVER: return "Server already initialized";
        case MISO_ERR_MISSING_ADDR: return "Server address not initialized";
        case MISO_ERR_SERVER: return "Generic server error";
        case MISO_ERR_INVALID_BACKLOG: return "Backlog must be greater than zero";
        case MISO_ERR_SERVER_NOT_INITIALIZED: return "Server not initialized";
        case MISO_ERR_INVALID_SERVER_FD: return "Invalid server file descriptor";
        case MISO_ERR_LISTEN: return "Failed to listen on socket";
        case MISO_ERR_FCNTL_FLAG_GET: return "Failed to get fcntl flags.";
        case MISO_ERR_FCNTL_FLAG_SET: return "Failed to set fcntl flags.";
        case MISO_ERR_ACCEPT: return "Failed to accept connection";
        default: return "Unknown error";
    }
}

/*
 *  Miso Address Create
 *  Creates an address for server as struct
 *  - ip: address string
 *  - port: port
 *  - addr: pointer to miso_addr_t output
 *  - ipv6: 0 -> ipv4, non-0 -> ipv6
 */
int miso_addr_crt(const char *ip, uint16_t port, miso_addr_t *addr, int ipv6);

/*
 * Miso Server Create IPv4 (TCP or UDP)
 * - type: TCP / UDP
 */
int miso_server_crt_ip4(const char *ip, uint16_t port, enum miso_block_type non_block, enum miso_protocol_type type, miso_server_t *out);

/*
 * Miso Server listen
 * Only needed for TCP.
 * For UDP, this is a no-op.
 */
int miso_server_listen(miso_server_t *server, int backlog);
int miso_server_accept(miso_server_t *server, miso_conn_t *out, enum miso_block_type block);

/*
 * Miso Server Create IPv6 (TCP or UDP)
 * - type: TCP / UDP
 */
int miso_server_crt_ip6(const char *ip, uint16_t port, enum miso_block_type non_block, enum miso_protocol_type type, miso_server_t *out);

/*
 * Miso Epoll Create
 * - ep: pointer to miso_epoll_t struct
 * - max_events: maximum number of events to allocate
 */
int miso_epoll_create(miso_epoll_t *ep, int max_events);

/*
 * Miso Epoll Add FD
 * - ep: pointer to miso_epoll_t
 * - fd: file descriptor to watch
 * - events: EPOLLIN, EPOLLOUT, etc
 */
int miso_epoll_add(miso_epoll_t *ep, int fd, uint32_t events);

//DOC GOES HERE
int miso_server_bind(miso_server_t *server, int fd);
//DOC GOES HERE
int miso_server_sock(miso_server_t *server, enum __socket_type sock, enum miso_block_type block);
#endif

/*
 * TODO: Move this TO-DO somewhre else when you find beter place.
 * - [ ] Add conn struct... (make so a ineer function is raw unix. outer is struct)
 * - [ ] Fix typos
 * - [ ] Better comments
 * - [ ] Add eppols
 * - [ ] Thread safety agnist race conditions (edge case. might skip)
 * - [ ] Add UDP
 * - [ ] Add IPv6
 * - [ ] Add QUIC
 * - [ ] Add more todo
 */
