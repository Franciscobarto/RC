#include "estruturas.h"
#include "utils.h"
#include "parser.h"
#include "connections.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>     
#include <signal.h>
#include <sys/socket.h>
#include <netdb.h>

sig_atomic_t keep_running = 1;

void sigint_handler(int sig){
    (void) sig;
    keep_running = 0;
}

int get_flags(int argc,char *argv[], char *peerport, char *ip, char *port){
    int opt;
    while ((opt = getopt(argc, argv, "m:n:p:")) != -1) {
        switch (opt) {
            case 'm':
                if (!verify_port(optarg)) {
                    printf("invalid peerport.\n");
                    return 1;
                }
                strcpy(peerport, optarg);
                break;
            case 'n':
                strcpy(ip, optarg);
                break;
            case 'p':
                if (!verify_port(optarg)) {
                    printf("invalid dsport.\n");
                    return 1;
                }
                strcpy(port, optarg);
                break;
            default:
                printf("invalid arguments\n");
                return 1;
        }
    }

    if (strcmp(peerport, "0") == 0) {
        printf("peerport is required\n");
        return 1;
    }

    return 0;
}

int main(int argc, char *argv[]){
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    signal(SIGPIPE, SIG_IGN);

    char peerport[6] = "0";
    char ip[MAX_IP] = DSIP; 
    char port[6] = DSPORT;
    
    if (get_flags(argc, argv, peerport, ip, port) != 0) return 1;

    int tcp_fd = peer_server_TCP(peerport);
    if (tcp_fd == -1) return 1;
    
    struct addrinfo *res;

    int fd = server_connect_UDP(&res, ip, port);
    if (fd == -1) return 1;

    read_command(&fd, res, peerport, ip, port, tcp_fd);
    
    freeaddrinfo(res);
    close(fd);
    return 0;
}