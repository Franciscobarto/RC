#include "parser.h"
#include "commands.h"   
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>


void read_command(connection conn, struct addrinfo *res, int peerport, const char *ip, const char *port,int tcp_fd){
    char command[MAX_CMD];
    user logged_user;
    char extra[2];
    char buffer[MAX_BUFFER];
    char user_ip[16];
    char user_port[16];
    char arg1[MAX_BUFFER];
    char arg2[MAX_BUFFER];
    int args;
    int is_logged_in = 0;

    fd_set readfd;
    int max_fd = tcp_fd;

    while(keep_running){

        FD_ZERO(&readfd);
        FD_SET(STDIN_FILENO, &readfd);
        FD_SET(tcp_fd, &readfd);
        printf("command: ");
        fflush(stdout);

        if(select(max_fd + 1, &readfd, NULL, NULL, NULL) < 0){  //ultimo argumento pode ser timeout
            if(!keep_running) break;
            break;
        }   

        if(FD_ISSET(STDIN_FILENO, &readfd)){
            if (fgets(buffer, sizeof(buffer), stdin) == NULL){
                if(!keep_running) break;
            break;
            }   
        
            args = sscanf(buffer, "%s %s %s %2s", command, arg1, arg2, extra);

            if (strcmp(command, "exit") == 0 && args == 1) {
                if(is_logged_in){
                    printf("need to logout first\n");
                    printf("---------------------------------\n");
                    continue;
                } else break;
            }

            if(args != 4){
                if (strcmp(command, "login") == 0 && args == 3) {
                    handle_login(conn, res, peerport, arg1, arg2, &logged_user, &is_logged_in);

                } else if (strcmp(command, "logout") == 0 && args == 1) {
                    handle_logout(conn, res, logged_user, &is_logged_in);

                } else if (strcmp(command, "unregister") == 0 && args == 1) {
                    handle_unregister(conn, res, logged_user, &is_logged_in);

                } else if (strcmp(command, "publish") == 0 && args == 3) {
                    publish_resource(conn, res, logged_user, &is_logged_in, arg1, arg2);

                } else if (strcmp(command, "remove") == 0 && args == 2) {
                    remove_resource(conn, res, logged_user, &is_logged_in, arg1);

                } else if (strcmp(command, "list") == 0 && args == 1) {
                    list_files(conn, res);

                } else if (strcmp(command, "versions") == 0 && args == 2) {
                    list_versions(ip, port, arg1);

                } else if (strcmp(command, "where") == 0 && args == 3) {
                    where_command(conn, res, arg1, arg2, user_ip, user_port);

                } else if (strcmp(command, "get") == 0 && args == 2) {
                    get_file(arg1, user_ip, user_port);
            
                } else {
                    printf("invalid command or arguments\n");
                }
            } else {
                printf("invalid command or arguments\n");
            }
            printf("---------------------------------\n");
        }
        if(FD_ISSET(tcp_fd, &readfd)){
            ssize_t n = read(tcp_fd, buffer, sizeof(buffer) - 1);
            if (n <= 0) {
                if (n == 0) {
                    printf("Server closed the connection\n");
                } else {
                    perror("read");
                }
                break;
            }
            buffer[n] = '\0';
            printf("Received from server: %s\n", buffer);
            snprintf(buffer, sizeof(buffer), "ACK\n");
            if (write(tcp_fd, buffer, strlen(buffer)) == -1) {
                perror("write");
                break;
            } 
        }
    }
}
