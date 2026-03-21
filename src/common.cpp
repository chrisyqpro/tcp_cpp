#include <cstdio>
#include <cstring>
#include <cerrno>

#include <unistd.h>
#include <sys/socket.h>

#include "common.h"

ssize_t send_n(int fd, const char* buf, std::size_t n)
{
    std::size_t total = 0;
    while (total < n) {
        ssize_t sent = send(fd, buf + total, n - total, MSG_NOSIGNAL);
        if (sent <= 0) {
            if (sent == -1 && errno == EINTR) {
                continue;
            }
            return -1;
        }
        total += static_cast<std::size_t>(sent);
    }
    return static_cast<ssize_t>(total);
}