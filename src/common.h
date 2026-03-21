#include <cstdint>
#include <sys/types.h>

#ifndef COMMON_H
#define COMMON_H

constexpr std::size_t MAXLINE = 4096;

constexpr long INTERVAL = 5L * 1000L * 1000L;

enum class ProgramMode { Client, Server };

enum class ParseResult { Ok, Help, Error };

struct Options {
    const char* ip = nullptr;
    std::uint16_t port = 0;
    bool auto_mode = false;
};

ssize_t send_n(int fd, const char* buf, std::size_t n);
void print_usage(const char* prog, ProgramMode mode);
ParseResult parse_args(int argc, char** argv, Options& opts, ProgramMode mode);

#endif