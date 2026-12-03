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