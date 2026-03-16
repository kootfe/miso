# Miso

Miso is a lightweight networking library for C/C++ that simplifies
socket programming and reduces boilerplate when building servers.

It provides a small abstraction layer over POSIX sockets and epoll,
while still keeping performance and low-level control.

⚠️ This project is currently in early alpha.

---

## Supported Operating Systems

- [x] Linux
- [ ] macOS
- [ ] Windows
- [ ] BSD

---

## Features

- Reduced socket boilerplate
- Simple server creation and management
- IPv4 support
- IPv6 support
- TCP support
- UDP support
- Epoll wrapper
- Structured error handling

Planned:

- QUIC support
- Client API
- Cross-platform event system
- C++ compatibility

---

## Building
```bash
just build
#or make release
```

## Example

```c
#include "miso.h"
#include <stdio.h>

int main()
{
    miso_server_t server = {0};

    if (miso_server_crt_ip4("0.0.0.0", 9000, MISO_BLOCK_OFF, TCP, &server) < 0) {
        fprintf(stderr, "Fail! %s\n", miso_errstr(server.error));
        return -1;
    }

    if (miso_server_listen(&server, 10) < 0) {
        fprintf(stderr, "Fail! %s\n", miso_errstr(server.error));
        return -1;
    }

    printf("Server running on port 9000\n");

    return 0;
}
```

---
Early development.
The API may change.
---
Reach me:
matrix: @kootfe:matrix.org
mastadon: @Koofte@uwu.social
reddit: u/Kootfe
mail: kofte.ssd@gmail.com
github: @kootfe
---
Project: https://github.com/kootfe/miso
