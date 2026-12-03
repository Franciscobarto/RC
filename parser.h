#ifndef PARSER_H
#define PARSER_H

#include "estruturas.h" 
#include <netdb.h>

void read_command(connection conn, struct addrinfo *res, const char *peerport, const char *ip, const char *port, int tcp_fd);

#endif
