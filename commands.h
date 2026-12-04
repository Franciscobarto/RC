#ifndef COMMANDS_H
#define COMMANDS_H

#include "estruturas.h"
#include <netdb.h> 

int handle_login(int *fd, struct addrinfo *res, const char *peerport, const char *id, const char *password, user *logged_user, int *is_logged_in);
int handle_logout(int *fd, struct addrinfo *res, user logged_user, int *is_logged_in);
int handle_unregister(int *fd, struct addrinfo *res, user logged_user, int *is_logged_in);
int publish_resource(int *fd, struct addrinfo *res, user logged_user, int *is_logged_in, const char *filename, const char *label);
int remove_resource(int *fd, struct addrinfo *res, user logged_user, int *is_logged_in, const char *filename);
int list_files(int *fd, struct addrinfo *res);
int list_versions(const char *ip, const char *port, const char *filename);
int read_list_versions(int tcp_fd);
int where_command(int *fd, struct addrinfo *res, const char *filename, const char *user_uid, char *user_ip, char *user_port, user logged_user, int is_logged_in);
int get_file(const char *filename, const char *user_ip, const char *user_port);
void handle_peer_get(int client_fd);
void handle_peer_request(int tcp_fd);

#endif