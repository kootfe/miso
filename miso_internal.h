#ifndef MISO_INTERNAL_H
#define MISO_INTERNAL_H

#ifndef MISO_INTERNAL_ALLOW_USAGE
#   error "Do not use internal header!"
#endif

#include "miso.h"

int _miso_set_blocking(int fd, enum miso_block_type block, miso_error_t *error);
int _miso_server_init(miso_server_t *server, enum __socket_type sock, enum miso_block_type block);
int _miso_server_init_ip6(miso_server_t *server, enum __socket_type sock, enum miso_block_type block, int onlyipv6);
int _miso_server_gen(miso_server_t *server, enum miso_block_type non_block, enum miso_protocol_type type, int only_ipv6);

#endif
