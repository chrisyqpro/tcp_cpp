#include <cstdio>
#include <cerrno>
#include <unistd.h>

#include "common.h"

ssize_t write_n(int fd, const char* vptr, size_t n)
{
    size_t written_total = 0;
    while (written_total < n) {
        ssize_t written = write(fd, vptr + written_total, n - written_total);
        if (written <= 0) {
            if (written == -1 && errno == EINTR) {
                continue;
            }
            perror("write error");
            return -1;
        }
        written_total += (size_t)written;
    }
    return n;
}
