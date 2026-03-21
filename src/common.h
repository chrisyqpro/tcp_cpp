#include <cstddef>
#include <sys/types.h>

#ifndef COMMON_H
#define COMMON_H

constexpr std::size_t MAXLINE = 4096;

ssize_t write_n(int fd, const char* vptr, std::size_t n);
ssize_t read_line(int fd, char* buf, std::size_t n);

#endif