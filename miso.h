#ifndef MISO_H
#define MISO_H

#include <stdint.h>
#include <sys/socket.h>

typedef uint32_t ip4_t;
//Create big-endian(network) and converts to host endian.
#define ip4(a, b, c, d) ntohl(((uint32_t)(capip4(a))<<24 | (uint32_t)(capip4(b))<<16 | (uint32_t)(capip4(c))<<8 | (uint32_t)(capip4(d))))
#define MISO_ADDR_ANY ip4(0,0,0,0)

static inline uint8_t capip4(int a){if(a<0)return 0;if(a>255)return 255;return a;}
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

typedef enum miso_error {
    MISO_OK = 0,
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
} miso_error_t;

enum miso_local_init_flags {
    MISO_INIT_ADDR = 1,
    MISO_INIT_SERVER = 1 << 1,
    MISO_INIT_LISTEN = 1 << 2,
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

#define case_return(val, ret) case val: return ret;

static inline const char *miso_errstr(miso_error_t error)
{
    switch (error) {
        case_return(MISO_OK, "Success")
        case_return(MISO_ERR_ALREADY_IN_USE, "Address or port already in use")
        case_return(MISO_ERR_BUSY, "Resource busy or locked")
        case_return(MISO_ERR_SOCK, "Failed to create socket")
        case_return(MISO_ERR_BIND, "Failed to bind socket to address")
        case_return(MISO_ERR_SOCKOPT, "Failed to set socket options")
        case_return(MISO_ERR_ADDR, "Invalid or malformed address")
        case_return(MISO_ERR_ALREADY_INITIALIZED_SERVER, "Server already initialized")
        case_return(MISO_ERR_MISSING_ADDR, "Server address not initialized")
        case_return(MISO_ERR_SERVER, "Generic server error")
        case_return(MISO_ERR_INVALID_BACKLOG, "Backlog must be greater than zero")
        case_return(MISO_ERR_SERVER_NOT_INITIALIZED, "Server not initialized")
        case_return(MISO_ERR_INVALID_SERVER_FD, "Invalid server file descriptor")
        case_return(MISO_ERR_LISTEN, "Failed to listen on socket")
        default: return "Unknown error";
    }
}

/*
 *  Miso Address Create IPv4
 *  Creates an address for server as struct, for IPv4 (TCP/UDP)
 *  - ip: IPv4 address in host endian
 *  - port: port
 *  - addr: pointer to miso_addr_t output
 */
int miso_addr_crt_ip4(ip4_t ip, uint16_t port, miso_addr_t *addr);

/*
 * Miso Server Initialize IPv4 TCP
 * Initializes server by creating fd and binding it.
 * Can toggle non_block.
 */
int miso_server_init_ip4_tcp(miso_server_t *server, enum miso_block_type non_block);

/*
 * Miso Server Initialize IPv4 UDP
 * Initializes server by creating fd and binding it.
 * Can toggle non_block.
 */
int miso_server_init_ip4_udp(miso_server_t *server, enum miso_block_type non_block);

/*
 * Miso Server Create IPv4 (TCP or UDP)
 * - type: TCP / UDP
 */
int miso_server_crt_ip4(ip4_t ip, uint16_t port, enum miso_block_type non_block, enum miso_server_type type, miso_server_t *out);

/*
 * Miso Server listen
 * Only needed for TCP.
 * For UDP, this is a no-op.
 */
int miso_server_listen(miso_server_t *server, int backlog);
typedef int(*accept_f_t)(struct sockaddr_in *addr, int client_fd, void *buf, size_t bufsize);
int miso_server_accept(miso_server_t *server, accept_f_t func, void* out, size_t outlen)
#endif

/*
 * TODO: Move this TO-DO somewhre else when you find beter place.
 * - [ ] Create a global 'server' struct;
 * - [ ] Fix typos
 * - [ ] Better comments
 * - [ ] Add eppols
 * - [ ] Thread safety agnist race conditions (edge case. might skip)
 * - [ ] Add UDP
 * - [ ] Add IPv6
 * - [ ] Add QUIC
 * - [ ] Add more todo
 */
