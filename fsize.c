//
// Created by Adnan Abdulle on 2025-11-06.
//
#include "write_read.h"
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>
#include <sys/un.h>
#include <pthread.h>
#include <stdlib.h>
#include <time.h>


struct threadArgs{
    uint32_t sleepTime;
    char * path;
    char * socket_path;

};

int connectSocket(char* path){

    int fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (fd == -1) {
        perror("socket");
        return -1;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof addr);

    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, path, sizeof(addr.sun_path) - 1);

    if (connect(fd, (struct sockaddr *)&addr, sizeof addr) == -1){
        perror("connect");
        close(fd);
        return -1;
    }
    return fd;
}


int writeToServer(int fd,  char* path){

    uint32_t path_len = (uint32_t)strlen(path);

    if (write_fully(fd, &path_len, sizeof (path_len)) != sizeof(path_len)){
        perror("write_fully failed");
        return -1;
    }

    if (write_fully(fd, path, path_len) != path_len){
        perror("write_fully failes");
        return -1;
    }

    return 0;
}

void readFromServer(int server_fd) {
    uint32_t len;

    if (read_fully(server_fd, &len, sizeof(len)) != sizeof(len)){
        perror("read_fully failed to get file len");
    }

    char * reply = malloc(len + 1);

    if (read_fully(server_fd, reply, len) != len) {
        perror("read_fully failed to read the reply message");
    }

    reply[len] = '\0';

    printf("%s\n", reply);

    free(reply);
}



void* thread(void* args){
    struct threadArgs *threads = (struct threadArgs *) args;

    struct timespec time;
    time.tv_sec = threads->sleepTime / 1000;
    time.tv_nsec = (threads->sleepTime % 1000) * 1000000;
    nanosleep(&time, NULL);
    int server_fd = connectSocket(threads->socket_path);
    writeToServer(server_fd, threads->path);
    readFromServer(server_fd);


    close(server_fd);
    free(args);
    return NULL;
}


int main(int argc, char* argv[]){


    if (argc < 5) {
        fprintf(stderr, "Inavlid arguements\n");
        return EXIT_FAILURE;
    }

    uint32_t min = (uint32_t) atoi(argv[2]);
    uint32_t max =  (uint32_t) atoi(argv[3]);
    int numPaths = argc - 4;
    pthread_t t[numPaths];
    srand(time(NULL));

    for (int i = 0; i < numPaths ; i++) {
        struct threadArgs *args = malloc(sizeof(struct threadArgs));
        uint32_t randomNum = (rand() % (max - min + 1)) + min;
        args->sleepTime = randomNum;
        args->path = argv[4 + i];
        args->socket_path = argv[1];
        pthread_create(&t[i], NULL, thread, args);

    }
    for (int i = 0; i < numPaths; ++i) {
        pthread_join(t[i], NULL);
    }


    return EXIT_SUCCESS;
}