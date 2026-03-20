#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <unistd.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "common.h"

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
    inet_pton(AF_INET, argv[1], &serv_addr.sin_addr);

    if (bind(listen_fd, (sockaddr*)&serv_addr, sizeof(serv_addr)) == -1) {
        std::perror("Fail to bind to IP/port");
        close(listen_fd);
        return 3;
    }

    if (listen(listen_fd, SOMAXCONN) == -1) {
        std::perror("Fail to setup listening");
        close(listen_fd);
        return 4;
    }

    sockaddr_in cli_addr;
    socklen_t cli_size = sizeof(cli_addr);
    std::memset(&cli_addr, 0, cli_size);
    int conn_fd = 0;
    while (true) {
        conn_fd = accept(listen_fd, (sockaddr*)&cli_addr, &cli_size);
        if (conn_fd == -1) {
            std::perror("Fail to accept client connection");
            continue;
        }

        pid_t child_pid = fork();
        if (child_pid == 0) {
            close(listen_fd);
            str_echo(conn_fd);
            std::exit(0);
        }
        close(conn_fd);
    }

    return 0;
}
