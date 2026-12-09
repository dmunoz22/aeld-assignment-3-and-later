#include <sys/syslog.h>
#include <syslog.h>
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <string.h>
#include <stdbool.h>
#include <signal.h>
#include <unistd.h>

#define     SOCKET_DATA     "/var/tmp/aesdsocketdata"

volatile bool caught_signal = false;

static void signal_handler(int signal_number)
{
    if ((signal_number == SIGINT) || (signal_number == SIGTERM)) {
        caught_signal = true;
    }
}

int init_daemon() {
    int pid = fork();

    if (pid < 0) {
        syslog(LOG_ERR, "Unable to fork");
        return -1;
    }

    if (pid == 0) {
        syslog(LOG_DEBUG, "Successfully forked");
        return 1;
    }

    return 0;
}

int main(int argc, char *argv[]) {
    openlog(NULL,0,LOG_USER);

    struct sigaction new_action;
    memset(&new_action, 0, sizeof(new_action));
    new_action.sa_handler = signal_handler;

    if (sigaction(SIGTERM, &new_action, NULL) != 0) {
        syslog(LOG_ERR, "Unable to set sigterm action");
        return -1;
    }

    if (sigaction(SIGINT, &new_action, NULL) != 0) {
        syslog(LOG_ERR, "Unable to set sigint action");
        return -1;
    }

    struct addrinfo *result;
    struct addrinfo hints;
    struct sockaddr accepted;

    int sockfd = socket(PF_INET, SOCK_STREAM, 0);

    if (sockfd < 0) {
        syslog(LOG_ERR, "Unable to open socket");
        return -1;
    }

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(NULL, "9000", &hints, &result) != 0) {
        syslog(LOG_ERR, "Unable to getaddrinfo");
        return -1;
    }

    socklen_t len = (socklen_t) sizeof(*result->ai_addr);

    if (bind(sockfd, result->ai_addr, len) != 0) {
        syslog(LOG_ERR, "Unable to bind");
        return -1;
    }

    if (argc > 1) {
        if (strcmp(argv[1], "-d") == 0) {
            int ret = init_daemon();
            if (ret != 1) return ret;
        }
    }

    if (listen(sockfd, 1) != 0) {
        syslog(LOG_ERR, "Unable to start listening");
        return -1;
    }

    while (!caught_signal) {
        socklen_t accepted_len = sizeof(accepted);
        int connfd = accept(sockfd, &accepted, &accepted_len);

        if (connfd < 0) {
            if (caught_signal) {
                break;
            }
            syslog(LOG_ERR, "Unable to accept connections");
            return -1;
        }

        char client_ip[16];
        const unsigned char *ip = (const unsigned char *)accepted.sa_data + 2;
        snprintf(client_ip, sizeof(client_ip), "%u.%u.%u.%u",
                 (unsigned int)ip[0], (unsigned int)ip[1],
                 (unsigned int)ip[2], (unsigned int)ip[3]);
        syslog(LOG_DEBUG, "Accepted connection from %s", client_ip);

        FILE *fptr;
        fptr = fopen(SOCKET_DATA, "a+");

        if (fptr == NULL) {
            syslog(LOG_ERR, "%s could not be opened", SOCKET_DATA);
            close(connfd);
            return -1;
        }

        char buffer[4096];
        size_t buffer_len = 0;

        while (!caught_signal && (buffer_len = recv(connfd, buffer, sizeof(buffer) - 1, 0)) > 0) {
            buffer[buffer_len] = '\0';
            syslog(LOG_DEBUG, "Received: %s", buffer);
            fputs(buffer, fptr);
            if (strchr(buffer, '\n') == NULL) {
                continue;
            }
            rewind(fptr);
            size_t bytes_read;
            while ((bytes_read = fread(buffer, 1, sizeof(buffer), fptr)) > 0) {
                send(connfd, buffer, bytes_read, 0);
            }
        }

        syslog(LOG_DEBUG, "Closed connection from %s", client_ip);
        close(connfd);
        fclose(fptr);
    }

    if (caught_signal) {
        syslog(LOG_DEBUG, "Caught signal, exiting");
    }
    freeaddrinfo(result);
    close(sockfd);
    if (remove(SOCKET_DATA) != 0) {
        syslog(LOG_ERR, "Unable to delete %s", SOCKET_DATA);
    }
}
