//! THIS IS NOT PART OF LIBRRARY, JUST TEST FOR LIBRARY, DONT SHIP IT, IGNORE UNSAFE CODE AND TYPOS !
#include "miso.h"
#include <sys/socket.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>


int accpet_in(struct sockaddr_in *addr, int client_fd, void *buf, size_t bufsize)
{
    ssize_t n = recv(client_fd, buf, bufsize, 0);
    if (n <= 0)
        return -1;
    send(client_fd, buf, n, 0);
    return n;
}

int main(void)
{
    miso_server_t server = {0};
    int srv_crt = miso_server_crt_ip4(ip4("127.0.0.1"), 8080, MISO_BLOCK_ON, TCP, &server);
    if (srv_crt < 0) {
        fprintf(stderr, "%s (errno: %d - %s)\n", miso_errstr(server.error), server.last_errno, strerror(server.last_errno));
        return -1;
    }
    int srv_lst = miso_server_listen(&server, 5);
    if (srv_lst < 0) {
        fprintf(stderr, "%s\n", miso_errstr(server.error));
        return -1;
    }

    char buf[1024];
    int n = miso_server_accept(&server, accpet_in, buf, sizeof(buf) - 1);
    buf[n] = 0;

    printf("%s\n", buf);
    close(server.server_fd);

    return 0;
}
