#include "utils.h"


int verify_port(const char *port) {
    if (!isdigit(*port)|| atoi(port) < 1 || atoi(port) > 65535) {
        return 0;
    }
    return 1;
}

int verify_uid(const char *UID) {
    if (strlen(UID) != 6) {
        printf("invalid uid\n");
        return 0;
    }
    for (int i = 0; i < 6; i++) {
        if (!isdigit(UID[i])) {
            printf("invalid uid\n");
            return 0;
        }
    }
    return 1;
}

int verify_password(const char *password) {
    if (strlen(password) != 8) {
        printf("invalid password\n");
        return 0;
    }
    for (int i = 0; i < 8; i++) {
        if (!isalnum(password[i])) {
            printf("invalid password\n");
            return 0;
        }
    }
    return 1;
}

int verify_filename(const char *filename){
    const char *dot = strrchr(filename, '.');

    if(strlen(filename) >= 24 || dot == NULL || dot == filename || strlen(dot + 1) != 3){
        printf("invalid filename\n");
        return 0;
    }

    for (const char *p = filename; p < dot; p++){
        if(!isalnum(*p) && *p != '-' && *p != '_'){
            printf("invalid filename\n");
            return 0;
        }
    }

    for (int i = 1; i <= 3; i++){
        if(!isalnum(dot[i])){
            printf("invalid filename\n");
            return 0;
        }
    }

    return 1;
}

int verify_label(const char *label){
    int len = strlen(label);

    if(len > 20 || len < 1){
        printf("invalid label\n");
        return 0;
    }

    for (const char *l = label; *l != '\0'; l++){
        if(!isalnum(*l) && *l != '-' && *l != '_'){
            printf("invalid label\n");
            return 0;
        }
    }

    return 1;
}

int file_size(struct stat *file_stat) {
  
    long f_size = file_stat->st_size;
    if (f_size < 0) {
        perror("ftell failed");
        return -1;
    }
    if (f_size > 10000000) {
        printf("file size exceeds maximum limit\n");
        return -1;
    }

    return (int)f_size;
}

int write_all(int fd, const void *buf, size_t len) {
    const char *ptr = (const char *)buf;
    size_t total = 0;

    while (total < len) {
        ssize_t n = write(fd, ptr + total, len - total);
        if (n <= 0) return -1;
        total += n;
    }

    return 0;
}

int read_all(int fd, void *buffer, size_t len) {
    char *ptr = buffer;
    size_t total = 0;

    while (total < len) {
        ssize_t n = read(fd, ptr + total, len - total);
        if (n <= 0) return -1;
        total += n;
    }
    return 0;
}

int read_until(int fd, char *buffer, size_t max_len, char delim) {
    size_t idx = 0;
    char c;

    while (idx < max_len - 1) {
        ssize_t n = read(fd, &c, 1);
        if (n <= 0) return -1;
        if (c == delim) break;
        buffer[idx++] = c;
    }
    buffer[idx] = '\0';
    return (int)idx;
}
