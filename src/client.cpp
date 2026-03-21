#include <cstdio>
#include <cstring>
#include <cerrno>

#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "common.h"

struct CopyToArgs {
    std::FILE* fp;
    int sock_fd;
};

void* copyto(void* arg)
{
    CopyToArgs* args = static_cast<CopyToArgs*>(arg);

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
        return nullptr;
    }

    if (shutdown(sock_fd, SHUT_WR) == -1) {
        std::perror("copyto shutdown(SHUT_WR)");
    }

    return nullptr;
}

void str_cli(std::FILE* fp, int sock_fd)
{
    pthread_t tid;

    CopyToArgs* args = new CopyToArgs{fp, sock_fd};

    int rc = pthread_create(&tid, nullptr, copyto, args);
    if (rc != 0) {
        delete args;
        errno = rc;
        std::perror("pthread_create");
        return;
    }

    char recv_buf[MAXLINE];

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

        if (std::fwrite(recv_buf, 1, static_cast<std::size_t>(n), stdout) !=
            static_cast<std::size_t>(n)) {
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

    str_cli(stdin, sock_fd);

    close(sock_fd);
    return 0;
}
