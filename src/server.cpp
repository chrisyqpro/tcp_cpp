#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <unistd.h>
// #include <csignal>

#include <sys/socket.h>
#include <sys/wait.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "common.h"

void sig_chld(int)
{
    int saved_errno = errno;

    while (waitpid(-1, nullptr, WNOHANG) > 0) {
    }

    errno = saved_errno;
}

void str_echo(int conn_fd)
{
    ssize_t n;
    char buf[MAXLINE];

    while (true) {
        n = read(conn_fd, buf, sizeof(buf));
        if (n == 0) {
            return;
        } else if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            std::perror("str_echo read error");
            return;
        } else {
            if (write_n(conn_fd, buf, n) != n) {
                std::perror("str_echo write error");
                return;
            }
        }
    }
}

int main(int argc, char** argv)
{
    if (argc != 3) {
        std::fputs("usage: tcp_server <IPaddress> <Port>\n", stderr);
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
    serv_addr.sin_port = htons(std::atoi(argv[2]));
    if (inet_pton(AF_INET, argv[1], &serv_addr.sin_addr) != 1) {
        std::fputs("Invalid IP address\n", stderr);
        close(listen_fd);
        return 3;
    }

    if (bind(listen_fd, (sockaddr*)&serv_addr, sizeof(serv_addr)) == -1) {
        std::perror("Fail to bind to IP/port");
        close(listen_fd);
        return 4;
    }

    if (listen(listen_fd, SOMAXCONN) == -1) {
        std::perror("Fail to setup listening");
        close(listen_fd);
        return 5;
    }

    struct sigaction sa;
    std::memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sig_chld;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;

    if (sigaction(SIGCHLD, &sa, nullptr) == -1) {
        std::perror("sigaction(SIGCHLD)");
        close(listen_fd);
        return 6;
    }

    while (true) {
        sockaddr_in cli_addr;
        socklen_t cli_size = sizeof(cli_addr);
        std::memset(&cli_addr, 0, cli_size);

        int conn_fd = accept(listen_fd, (sockaddr*)&cli_addr, &cli_size);
        if (conn_fd == -1) {
            if (errno == EINTR) {
                continue;
            }
            std::perror("Fail to accept client connection");
            continue;
        }

        pid_t child_pid = fork();
        if (child_pid == -1) {
            std::perror("fork");
            close(conn_fd);
            continue;
        }
        if (child_pid == 0) {
            close(listen_fd);
            str_echo(conn_fd);
            close(conn_fd);
            _exit(0);
        }
        close(conn_fd);
    }

    return 0;
}
