#ifndef UTILS_H
#define UTILS_H

#include "estruturas.h"
#include <ctype.h>
#include <string.h>
#include <stdio.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/stat.h>   

int verify_port(const char *port);
int verify_uid(const char *UID);
int verify_password(const char *password) ;
int verify_filename(const char *filename);
int verify_label(const char *label);
int file_size(struct stat *file_stat);
int write_all(int fd, const void *buf, size_t len);
int read_all(int fd, void *buffer, size_t len);
int read_until(int fd, char *buffer, size_t max_len, char delim);

#endif