//
// Created by Adnan Abdulle on 2025-11-06.
//


#include "write_read.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <errno.h>
#include <sys/un.h>
#include <poll.h>

int createSocket(char* path){
    if (unlink(path) == -1 && errno != ENOENT){
        perror("unlink");
        exit(EXIT_FAILURE);
    }

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) {
        perror("socket");
        exit(EXIT_FAILURE);
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof addr);

    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path, sizeof(addr.sun_path) - 1);

    if (bind(fd, (struct sockaddr *)&addr, sizeof addr) == -1){
        perror("bind");
        close(fd);
        exit(EXIT_FAILURE);
    }

    if (listen(fd, 4) == -1) {
        perror("listen");
        close(fd);
        exit(EXIT_FAILURE);
    }

    return fd;
}

char * readFromClient(int client_fd){

    uint32_t path_len;

    size_t n = read_fully(client_fd, &path_len, sizeof(path_len));

    if (n == 0){
        return NULL;
    }
    if (n != sizeof(path_len)){
        perror("read_fully failed");
        return NULL;
    }

    char * path = malloc((size_t)path_len + 1);
    if (!path){
        perror("malloc failed");
        return NULL;
    }

    if (read_fully(client_fd, path, path_len) != (ssize_t)path_len){
        perror("read_fully failed");
        free(path);
        return NULL;
    }

    path[path_len] = '\0';
    return path;
}

void writeToClient(int client_fd, uint32_t fileSize, char* path){

    uint32_t len = snprintf(NULL, 0, "File: %s File size: %u", path, fileSize );

    char* reply = malloc(len + 1);

    snprintf(reply, len + 1, "File: %s File size: %u", path, fileSize );

    write_fully(client_fd, &len, sizeof len);
    if (write_fully(client_fd, reply, len) != len){
        perror("write_fully failed");
    }
}


uint32_t readFile(char* file){
    int fd = open(file, O_RDONLY);
    if (fd == -1) {
        perror("Error: open failed");
        return -1;
    }

    struct stat sb;
    if (fstat(fd, &sb) == -1) {
        perror("Error: fstat failed");
        close(fd);
        return -1;
    }
    if (!S_ISREG(sb.st_mode)){
        fprintf(stderr, "Error: This is not a regular file:%s\n", file);
        close(fd);
        return -1;
    }

    return sb.st_size;
}



int main(int argc, char* argv[]){

    if (argc != 2) {
        fprintf(stderr, "Usage: %s <socket_path> <file>\n", argv[0]);
        return EXIT_FAILURE;
    }

    int client_fd;
    int server_fd = createSocket(argv[1]);
    char * path;
    uint32_t size;

    struct pollfd pollfds[10];
    int count = 1;

    pollfds[0].fd = server_fd;
    pollfds[0].events = POLLIN;

    while(1){

        if(poll(pollfds, count, -1) < 0){
            if (errno == EINTR){
                continue;
            }
            perror("poll failed");
            return EXIT_FAILURE;
        }

        if (pollfds[0].revents & POLLIN){
            client_fd = accept(server_fd, NULL, NULL);
            if (client_fd == -1) {
                if (errno == EINTR) {
                    continue;
                }
                perror("accept");
                continue;
            }
            printf("\nClient connected, handling request...\n");
            pollfds[count].fd = client_fd;
            pollfds[count].events = POLLIN;
            count++;
        }

        for (int i = 1; i < count; ++i) {

            if (pollfds[i].revents & POLLIN){
                path = readFromClient(pollfds[i].fd);
                if (path == NULL) {
                    pollfds[i].revents = 0;
                    close(pollfds[i].fd);
                    pollfds[i] = pollfds[count - 1];
                    count--;
                    i--;
                    continue;
                }
                size = readFile(path);
                writeToClient(pollfds[i].fd, size, path);
                free(path);
                pollfds[i].revents = 0;
                close(pollfds[i].fd);
                pollfds[i] = pollfds[count - 1];
                count--;
                i--;
            }
        }
    }

}