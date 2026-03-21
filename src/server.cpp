#include <cstdio>
#include <cstring>
#include <cerrno>

#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "common.h"

void str_echo(int conn_fd)
{
    char buf[MAXLINE];

    while (true) {
        ssize_t n = read(conn_fd, buf, sizeof(buf));
        if (n == 0) {
            return;
        }
        if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::perror("str_echo read");
            return;
        }
        if (send_n(conn_fd, buf, static_cast<std::size_t>(n)) != n) {
            std::perror("str_echo send_n");
            return;
        }
    }
}

void* doit(void* arg)
{
    int conn_fd = *static_cast<int*>(arg);
    delete static_cast<int*>(arg);

    std::printf("[thread %lu] client connected\n",
                static_cast<unsigned long>(pthread_self()));

    str_echo(conn_fd);

    std::printf("[thread %lu] client disconnected\n",
                static_cast<unsigned long>(pthread_self()));
    close(conn_fd);
    return nullptr;
}

int main(int argc, char** argv)
{
    Options opts;
    ParseResult pr = parse_args(argc, argv, opts, ProgramMode::Server);

    if (pr == ParseResult::Help) {
        return 0;
    }
    if (pr == ParseResult::Error) {
        return 1;
    }

    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd == -1) {
        std::perror("Fail to create socket");
        return 2;
    }

    sockaddr_in serv_addr;
    std::memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(opts.port);
    if (inet_pton(AF_INET, opts.ip, &serv_addr.sin_addr) != 1) {
        std::fputs("Invalid IP address\n", stderr);
        close(listen_fd);
        return 3;
    }

    if (bind(listen_fd, reinterpret_cast<sockaddr*>(&serv_addr),
             sizeof(serv_addr)) == -1) {
        std::perror("Fail to bind to IP/port");
        close(listen_fd);
        return 4;
    }

    if (listen(listen_fd, SOMAXCONN) == -1) {
        std::perror("Fail to setup listening");
        close(listen_fd);
        return 5;
    }

    std::printf("server listening on %s:%s\n", argv[1], argv[2]);

    while (true) {
        sockaddr_in cli_addr;
        socklen_t cli_size = sizeof(cli_addr);
        std::memset(&cli_addr, 0, cli_size);

        int conn_fd = accept(listen_fd, reinterpret_cast<sockaddr*>(&cli_addr),
                             &cli_size);
        if (conn_fd == -1) {
            if (errno == EINTR) {
                continue;
            }
            std::perror("accept");
            continue;
        }

        int* arg = new int(conn_fd);
        pthread_t tid;
        int rc = pthread_create(&tid, nullptr, doit, arg);
        if (rc != 0) {
            errno = rc;
            std::perror("pthread_create");
            close(conn_fd);
            delete arg;
            continue;
        }
        rc = pthread_detach(tid);
        if (rc != 0) {
            errno = rc;
            std::perror("pthread_detach");
            close(conn_fd);
            continue;
        }
    }

    close(listen_fd);
    return 0;
}
