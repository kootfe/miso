#include "miso.h"
#include "arpa/inet.h"
#include <sys/socket.h>
#include <stdio.h>
#include <unistd.h>
#include <string.h>


int accpet_in(struct sockaddr_in *addr, int client_fd, void *buf, size_t bufsize)
{
    ssize_t n = recv(client_fd, buf, bufsize, 0);
    if (n <= 0)
        return -1;
    return n;
}

int main(void)
{
    miso_server_t server = {0};
    int srv_crt = miso_server_crt_ip4(ip4(127,0,0,1), 8080, MISO_BLOCK_ON, TCP, &server);
    if (srv_crt < 0) {
        fprintf(stderr, "%s (errno: %d - %s)\n", miso_errstr(server.error), server.last_errno, strerror(server.last_errno));
        return -1;
    }
    int srv_lst = miso_server_listen(&server, 5);
    if (srv_lst < 0) {
        fprintf(stderr, "%s\n", miso_errstr(server.error));
        return -1;
    }

    int new_sock = accept(server.server_fd, 0, 0); // Its more common to use NULL, wich is 0. SO this works too.
    if (new_sock < 0)
        return -1;

    char buf[1024];
    miso_server_accept(&server, accpet_in, buf, sizeof(buf));

    printf("%s\n", buf);
    send(new_sock, buf, n, 0);
    close(new_sock);
    close(server.server_fd);

    return 0;
}
