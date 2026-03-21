#include <cstddef>
#include <sys/types.h>

#ifndef COMMON_H
#define COMMON_H

constexpr std::size_t MAXLINE = 4096;

ssize_t send_n(int fd, const char* buf, std::size_t n);

#endif