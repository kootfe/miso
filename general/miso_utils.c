#define MISO_INTERNAL_ALLOW_USAGE
#include "../miso_internal.h"
#include <fcntl.h>

int _miso_set_blocking(int fd, enum miso_block_type block, miso_error_t *error)
{
    if (block == MISO_BLOCK_AUTO) return 0;
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0) { *error = MISO_ERR_FCNTL_FLAG_GET; return -1; }
    if (fcntl(fd, F_SETFL, (block == MISO_BLOCK_OFF) ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK)) < 0) {
        *error = MISO_ERR_FCNTL_FLAG_SET;
        return -1;
    }
    return 0;
}
