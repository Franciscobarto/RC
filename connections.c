#include "connections.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h> 

int server_connect_UDP(struct addrinfo **res, 
     const char *ip, const char *port) {

    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd < 0) {
        perror("socket creation failed");
        return -1;
    };

    struct addrinfo hints;
    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;

    if (getaddrinfo(ip, port, &hints, res) != 0) {
        perror("getaddrinfo failed");
        close(fd);
        return -1;
    }

    struct timeval tv = {
        .tv_sec = 5,
        .tv_usec = 0
    };

    if (setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv)) < 0) {
        perror("setsockopt failed");
        close(fd);
        freeaddrinfo(*res);
        return -1;
    }

    return fd;
}

int server_connect_TCP(const char *ip, const char *port){
    int fd;
    struct addrinfo hints, *res;

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1){
        perror("socket creation failed");
        return -1;
    }

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(ip, port, &hints, &res) != 0) {
        perror("getaddrinfo failed");
        close(fd);
        return -1;
    }

    if (connect(fd, res->ai_addr, res->ai_addrlen) == -1) {
        perror("connect failed");
        freeaddrinfo(res);
        close(fd);
        return -1;
    }
    
    freeaddrinfo(res);
    return fd;
}

int peer_server_TCP(const char *peerport){
    int fd;
    struct addrinfo hints, *res;

    fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd == -1) {
        perror("socket creation failed");
        return -1;
    }

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;
    if (getaddrinfo(NULL, peerport, &hints, &res) != 0) {
        perror("getaddrinfo failed");
        close(fd);
        return -1;
    }

    if (bind(fd, res->ai_addr, res->ai_addrlen) == -1) {
        perror("bind failed");
        close(fd);
        freeaddrinfo(res);
        return -1;
    }

    if(listen(fd, 5) == -1) {
        perror("listen failed");
        freeaddrinfo(res);
        close(fd);
        return -1;
    }

    freeaddrinfo(res);
    return fd;
}