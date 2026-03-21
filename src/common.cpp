#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <cerrno>

#include <unistd.h>
#include <sys/socket.h>

#include "common.h"

namespace
{
bool parse_port(const char* s, std::uint16_t& port_out)
{
    if (s == nullptr || *s == '\0') {
        return false;
    }

    char* end = nullptr;
    errno = 0;
    long value = std::strtol(s, &end, 10);

    if (errno != 0 || end == s || *end != '\0') {
        return false;
    }

    if (value < 1 || value > 65535) {
        return false;
    }

    port_out = static_cast<std::uint16_t>(value);
    return true;
}
} // namespace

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

void print_usage(const char* prog, ProgramMode mode)
{
    if (mode == ProgramMode::Client) {
        std::fprintf(stderr, "usage: %s <IPaddress> <Port> [--auto]\n", prog);
    } else {
        std::fprintf(stderr, "usage: %s <IPaddress> <Port>\n", prog);
    }
}

ParseResult parse_args(int argc, char** argv, Options& opts, ProgramMode mode)
{
    const char* ip_arg = nullptr;
    const char* port_arg = nullptr;

    opts.ip = nullptr;
    opts.port = 0;
    opts.auto_mode = false;

    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];

        if (std::strcmp(arg, "--help") == 0) {
            print_usage(argv[0], mode);
            return ParseResult::Help;
        }

        if (std::strcmp(arg, "--auto") == 0) {
            if (mode != ProgramMode::Client) {
                std::fprintf(stderr, "--auto is only valid for the client\n");
                print_usage(argv[0], mode);
                return ParseResult::Error;
            }
            opts.auto_mode = true;
            continue;
        }

        if (arg[0] == '-') {
            std::fprintf(stderr, "unknown option: %s\n", arg);
            print_usage(argv[0], mode);
            return ParseResult::Error;
        }

        if (ip_arg == nullptr) {
            ip_arg = arg;
        } else if (port_arg == nullptr) {
            port_arg = arg;
        } else {
            std::fputs("too many positional arguments\n", stderr);
            print_usage(argv[0], mode);
            return ParseResult::Error;
        }
    }

    if (ip_arg == nullptr || port_arg == nullptr) {
        print_usage(argv[0], mode);
        return ParseResult::Error;
    }

    opts.ip = ip_arg;

    if (!parse_port(port_arg, opts.port)) {
        std::fprintf(stderr, "invalid port: %s\n", port_arg);
        print_usage(argv[0], mode);
        return ParseResult::Error;
    }

    return ParseResult::Ok;
}