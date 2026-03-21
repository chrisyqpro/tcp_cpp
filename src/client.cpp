#include <cstdio>
#include <cstring>
#include <cerrno>

#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "common.h"

struct SenderArgs {
    std::FILE* fp;
    int sock_fd;
    bool auto_mode;
};

static bool write_server_prefixed(const char* buf, std::size_t n,
                                  bool& at_line_start)
{
    static constexpr const char* prefix = "server > ";
    static constexpr std::size_t prefix_len = 9;

    for (std::size_t i = 0; i < n; ++i) {
        if (at_line_start) {
            if (std::fwrite(prefix, 1, prefix_len, stdout) != prefix_len) {
                return false;
            }
            at_line_start = false;
        }

        if (std::fwrite(&buf[i], 1, 1, stdout) != 1) {
            return false;
        }

        if (buf[i] == '\n') {
            at_line_start = true;
        }
    }

    return true;
}

void* copyto(void* arg)
{
    SenderArgs* args = static_cast<SenderArgs*>(arg);

    std::FILE* fp = args->fp;
    int sock_fd = args->sock_fd;
    delete args;

    char send_buf[MAXLINE];

    while (std::fgets(send_buf, MAXLINE, fp) != nullptr) {
        std::size_t len = std::strlen(send_buf);
        if (send_n(sock_fd, send_buf, len) != static_cast<ssize_t>(len)) {
            if (errno == EPIPE || errno == ECONNRESET) {
                std::fputs("server connection lost\n", stderr);
            } else {
                std::perror("copyto send_n");
            }
            shutdown(sock_fd, SHUT_RDWR);
            return nullptr;
        }
    }

    if (std::ferror(fp)) {
        std::perror("copyto fgets");
        shutdown(sock_fd, SHUT_WR);
        return nullptr;
    }

    if (shutdown(sock_fd, SHUT_WR) == -1) {
        std::perror("copyto shutdown(SHUT_WR)");
    }
    return nullptr;
}

void* autosend(void* arg)
{
    SenderArgs* args = static_cast<SenderArgs*>(arg);
    int sock_fd = args->sock_fd;
    delete args;

    std::uint64_t count = 0;
    char send_buf[MAXLINE];

    timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = INTERVAL;

    while (true) {
        ++count;

        int len = std::snprintf(send_buf, sizeof(send_buf), "Message %llu\n",
                                static_cast<unsigned long long>(count));
        if (len < 0 || static_cast<std::size_t>(len) >= sizeof(send_buf)) {
            std::fputs("autosend snprintf error\n", stderr);
            shutdown(sock_fd, SHUT_RDWR);
            return nullptr;
        }

        if (send_n(sock_fd, send_buf, static_cast<std::size_t>(len)) != len) {
            if (errno == EPIPE || errno == ECONNRESET) {
                std::fputs("server connection lost\n", stderr);
            } else {
                std::perror("autosend send_n");
            }
            shutdown(sock_fd, SHUT_RDWR);
            return nullptr;
        }

        while (nanosleep(&ts, &ts) == -1) {
            if (errno != EINTR) {
                std::perror("autosend nanosleep");
                shutdown(sock_fd, SHUT_RDWR);
                return nullptr;
            }
        }

        ts.tv_sec = 0;
        ts.tv_nsec = INTERVAL;
    }
}

void str_cli(std::FILE* fp, int sock_fd, bool auto_mode)
{
    pthread_t tid;

    SenderArgs* args = new SenderArgs{fp, sock_fd, auto_mode};
    void* (*sender_fn)(void*) = auto_mode ? autosend : copyto;

    int rc = pthread_create(&tid, nullptr, sender_fn, args);
    if (rc != 0) {
        delete args;
        errno = rc;
        std::perror("pthread_create");
        return;
    }

    char recv_buf[MAXLINE];
    bool at_line_start = true;

    while (true) {
        ssize_t n = read(sock_fd, recv_buf, sizeof(recv_buf));

        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::perror("str_cli read");
            shutdown(sock_fd, SHUT_RDWR);
            pthread_cancel(tid);
            pthread_join(tid, nullptr);
            return;
        }

        if (n == 0) {
            std::fputs("server closed connection\n", stderr);
            shutdown(sock_fd, SHUT_RDWR);
            pthread_cancel(tid);
            pthread_join(tid, nullptr);
            return;
        }

        if (!write_server_prefixed(recv_buf, static_cast<std::size_t>(n),
                                   at_line_start)) {
            std::perror("str_cli stdout fwrite");
            shutdown(sock_fd, SHUT_RDWR);
            pthread_cancel(tid);
            pthread_join(tid, nullptr);
            return;
        }
        std::fflush(stdout);
    }
}

int main(int argc, char** argv)
{
    Options opts;
    ParseResult pr = parse_args(argc, argv, opts, ProgramMode::Client);

    if (pr == ParseResult::Help) {
        return 0;
    }
    if (pr == ParseResult::Error) {
        return 1;
    }

    int sock_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (sock_fd == -1) {
        std::perror("Fail to create socket");
        return 2;
    }

    sockaddr_in serv_addr;
    std::memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(opts.port);
    if (inet_pton(AF_INET, opts.ip, &serv_addr.sin_addr) != 1) {
        std::fputs("Invalid IP address\n", stderr);
        close(sock_fd);
        return 3;
    }

    if (connect(sock_fd, (sockaddr*)&serv_addr, sizeof(serv_addr)) == -1) {
        std::perror("Fail to connect to IP/port");
        close(sock_fd);
        return 3;
    }

    str_cli(stdin, sock_fd, opts.auto_mode);

    close(sock_fd);
    return 0;
}
