#include "../miso.h"
#include <unistd.h>

int miso_clean_server(miso_server_t *server) 
{
    close(server->server_fd);
    server->error = MISO_OK;
    return 0;
}
