#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <unistd.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#include "common.h"

void str_cli(std::FILE* fp, int sock_fd)
{
    char send_buf[MAXLINE];
    char recv_buf[MAXLINE];

    while (std::fgets(send_buf, MAXLINE, fp) != nullptr) {
        if (write_n(sock_fd, send_buf, std::strlen(send_buf)) !=
            (ssize_t)(std::strlen(send_buf))) {
            std::perror("str_cli write error");
            return;
        }
        if (read_line(sock_fd, recv_buf, MAXLINE) <= 0) {
            std::perror("str_cli read error");
        }
        std::fputs(recv_buf, stdout);
    }
}

int main(int argc, char** argv)
{
    if (argc != 3) {
        std::fputs("usage: tcp_cli <IPaddress> <Port>\n", stderr);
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
    serv_addr.sin_port = htons(std::atoi(argv[2]));
    inet_pton(AF_INET, argv[1], &serv_addr.sin_addr);

    if (connect(sock_fd, (sockaddr*)&serv_addr, sizeof(serv_addr)) == -1) {
        std::perror("Fail to connect to IP/port");
        close(sock_fd);
        return 3;
    }

    str_cli(stdin, sock_fd);

    return 0;
}
