#include <cstdio>
#include <cstdlib>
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
        if (write_n(sock_fd, send_buf, len) != static_cast<ssize_t>(len)) {
            std::perror("copyto write_n");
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

    rc = pthread_detach(tid);
    if (rc != 0) {
        errno = rc;
        std::perror("pthread_detach");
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
            return;
        }

        if (n == 0) {
            return;
        }

        if (write_n(STDOUT_FILENO, recv_buf, static_cast<std::size_t>(n)) !=
            n) {
            std::perror("str_cli stdout write_n");
            return;
        }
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
    if (inet_pton(AF_INET, argv[1], &serv_addr.sin_addr) != 1) {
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
