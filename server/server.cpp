#include <cstdio>
#include <cstdlib>
#include <cerrno>
#include <cstring>
#include <unistd.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

void str_echo(int conn_fd);

int main(int argc, char** argv)
{
    int listen_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_fd == -1) {
        perror("Fail to create socket");
        return 1;
    }

    sockaddr_in serv_addr;
    memset(&serv_addr, 0, sizeof(serv_addr));

    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(8023);
    serv_addr.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (bind(listen_fd, (sockaddr*)&serv_addr, sizeof(serv_addr)) == -1) {
        perror("Fail to bind to IP/port");
        close(listen_fd);
        return 2;
    }

    if (listen(listen_fd, SOMAXCONN) == -1) {
        perror("Fail to setup listening");
        close(listen_fd);
        return 3;
    }

    sockaddr_in cli_addr;
    socklen_t cli_size = sizeof(cli_addr);
    memset(&cli_addr, 0, cli_size);
    int conn_fd = 0;
    while (true) {
        conn_fd = accept(listen_fd, (sockaddr*)&cli_addr, &cli_size);
        if (conn_fd == -1) {
            perror("Fail to accept client connection");
            continue;
        }

        pid_t child_pid = fork();
        if (child_pid == 0) {
            close(listen_fd);
            str_echo(conn_fd);
            exit(0);
        }
        close(conn_fd);
    }

    return 0;
}

void str_echo(int conn_fd)
{
    ssize_t n;
    char buf[4096];

    while (true) {
        n = read(conn_fd, buf, sizeof(buf));
        if (n == 0) {
            return;
        } else if (n < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("stc_echo read error");
            return;
        } else {
            ssize_t written_total = 0;
            while (written_total < n) {
                ssize_t written =
                    write(conn_fd, buf + written_total, n - written_total);
                if (written < 0) {
                    if (errno == EINTR) {
                        continue;
                    }
                    perror("stc_echo write error");
                    return;
                }
                written_total += written;
            }
        }
    }
}