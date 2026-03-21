#include <cstdio>
#include <cstring>
#include <cerrno>
#include <unistd.h>

#include "common.h"

ssize_t write_n(int fd, const char* buf, std::size_t n)
{
    std::size_t total = 0;
    while (total < n) {
        ssize_t written = write(fd, buf + total, n - total);
        if (written <= 0) {
            if (written == -1 && errno == EINTR) {
                continue;
            }
            return -1;
        }
        total += static_cast<std::size_t>(written);
    }
    return static_cast<ssize_t>(total);
}

ssize_t read_line(int fd, char* buf, std::size_t n)
{
    if (n == 0)
        return -1;

    std::size_t total = 0;
    while (total + 1 < n) {
        ssize_t received = read(fd, buf + total, n - 1 - total);

        if (received < 0) {
            if (errno == EINTR) {
                continue;
            }
            return -1;
        } else if (received == 0) {
            break;
        }

        total += (std::size_t)received;

        if (std::memchr(buf, '\n', total) != nullptr) {
            break;
        }
    }

    buf[total] = '\0';
    return (ssize_t)total;
}