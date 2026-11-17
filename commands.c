#include "commands.h"
#include "utils.h"      
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <errno.h>
#include <sys/stat.h>   

int server_connect_TCP(const char *ip, const char *port);

int handle_login(connection conn, struct addrinfo *res, int peerport, const char *id, const char *password, user *logged_user, int *is_logged_in) {
    char buffer[MAX_BUFFER];
    ssize_t n;

    if (*is_logged_in) {
        printf("already logged in\n");
        return 1;
    }

    if (!verify_uid(id) || !verify_password(password)) return 1;

    snprintf(buffer, sizeof(buffer), "LIN %s %s %d\n", id, password, peerport);
    if (sendto(conn.fd, buffer, strlen(buffer), 0, res->ai_addr, res->ai_addrlen) == -1) exit(1);

    conn.addrlen = sizeof(conn.addr);
    n = recvfrom(conn.fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&conn.addr, &conn.addrlen);
    if (n == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            printf("didn't receive a server response. try again\n");
            return 1;
        } else {
            exit(1);
        }
    }

    buffer[n] = '\0';

    char response[4];

    if (sscanf(buffer, "RLI %s", response) == 1){
        if (strcmp(response, "OK") == 0) {
            *is_logged_in = 1;
            printf("successful login\n");
        } else if (strcmp(response, "NOK") == 0) {
            printf("incorrect login attempt\n");
        } else if (strcmp(response, "REG") == 0) {
            *is_logged_in = 1;
            printf("new user registered\n");
        }
    } else {
        printf("unexpected server response\n");
    }

    if (*is_logged_in) {
        set_id(logged_user, id);
        set_password(logged_user, password);
    }

    return 0;
}

int handle_logout(connection conn, struct addrinfo *res, user logged_user, int *is_logged_in) {
    char buffer[MAX_BUFFER];
    ssize_t n;

    if (!*is_logged_in) {
        printf("user not logged in\n");
        return 1;
    }

    snprintf(buffer, sizeof(buffer), "LOU %s %s\n", get_id(&logged_user), get_password(&logged_user));
    if(sendto(conn.fd, buffer, strlen(buffer), 0, res->ai_addr, res->ai_addrlen) == -1) exit(1);

    conn.addrlen = sizeof(conn.addr);
    n = recvfrom(conn.fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&conn.addr, &conn.addrlen);
    if (n == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            printf("timeout waiting for server response\n");
            return 1;
        } else {
            exit(1);
        }
    }
    buffer[n] = '\0';

    char response[4];

    if(sscanf(buffer, "RLO %s", response) == 1){
        if(strcmp(response, "OK") == 0){
            *is_logged_in = 0;
            printf("successful logout\n");
        } else if(strcmp(response, "NLG") == 0){
            printf("user not logged in\n");
        } else if(strcmp(response, "UNR") == 0){
            printf("unknown user\n");
        } else if(strcmp(response, "WRP") == 0){
            printf("unsuccessful logout\n");
        }
    } else {
        printf("unexpected server response\n");
    }
    return 0; 
}

int handle_unregister(connection conn, struct addrinfo *res, user logged_user, int *is_logged_in) {
    char buffer[MAX_BUFFER];
    ssize_t n;

    if (!*is_logged_in) {
        printf("user not logged in/registered\n");
        return 1;
    }

    snprintf(buffer, sizeof(buffer), "UNR %s %s\n", get_id(&logged_user), get_password(&logged_user));
    if(sendto(conn.fd, buffer, strlen(buffer), 0, res->ai_addr, res->ai_addrlen) == -1) exit(1);

    conn.addrlen = sizeof(conn.addr);
    n = recvfrom(conn.fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&conn.addr, &conn.addrlen);
    if(n == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            printf("timeout waiting for server response\n");
            return 1;
        } else {
            exit(1);
        }
    }
    buffer[n] = '\0';

    char response[4];

    if(sscanf(buffer, "RUR %s", response) == 1){
        if(strcmp(response, "OK") == 0){
            *is_logged_in = 0;
            printf("successful unregister\n");
        } else if(strcmp(response, "NOK") == 0){
            printf("incorrect unregister attempt\n");
        } else if(strcmp(response, "UNR") == 0){
            printf("unknown user\n");
        } else if(strcmp(response, "WRP") == 0){
            printf("unsuccessful unregister\n");
        }
    } else {
        printf("unexpected server response\n");
    }
    return 0; 
}

int publish_resource(connection conn, struct addrinfo *res, user logged_user, int *is_logged_in, const char *filename, const char *label){
    char buffer[MAX_BUFFER];
    ssize_t n;
    struct stat file_stat;

    if (!*is_logged_in) {
        printf("user not logged in\n");
        return 1;
    }

    if (!verify_filename(filename) || !verify_label(label)) return 1;

    if(stat(filename, &file_stat) == -1){
        printf("file does not exist in the local directory\n");
        return 0;
    }

    long f_size = file_stat.st_size;
    snprintf(buffer, sizeof(buffer), "PUB %s %s %s %ld %s\n", get_id(&logged_user), get_password(&logged_user), filename, f_size, label);
    if (sendto(conn.fd, buffer, strlen(buffer), 0, res->ai_addr, res->ai_addrlen) == -1) exit(1);

    conn.addrlen = sizeof(conn.addr);
    n = recvfrom(conn.fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&conn.addr, &conn.addrlen);
    if(n == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            printf("timeout waiting for server response\n");
            return 1;
        } else {
            exit(1);
        }
    }
    buffer[n] = '\0';

    char response[4];

    if(sscanf(buffer, "RPB %s", response) == 1){
        if(strcmp(response, "OK") == 0){
            printf("successful publication\n");
        } else if(strcmp(response, "NLG") == 0){
            printf("user not logged in\n");
        } else if(strcmp(response, "UNR") == 0){
            printf("unknown user\n");
        } else if(strcmp(response, "WRP") == 0){
            printf("wrong password\n");
        } else if(strcmp(response, "NOK") == 0){               
            printf("unsuccessful publish\n");
        }
    } else {
        printf("unexpected server response\n");
    }
    return 0; 
}

int remove_resource(connection conn, struct addrinfo *res, user logged_user, int *is_logged_in, const char *filename){
    char buffer[MAX_BUFFER];
    ssize_t n;

    if (!*is_logged_in) {
        printf("user not logged in\n");
        return 1;
    }

    if (!verify_filename(filename)) return 1;

    snprintf(buffer, sizeof(buffer), "REM %s %s %s\n", get_id(&logged_user), get_password(&logged_user), filename);
    if (sendto(conn.fd, buffer, strlen(buffer), 0, res->ai_addr, res->ai_addrlen) == -1) exit(1);

    conn.addrlen = sizeof(conn.addr);
    n = recvfrom(conn.fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&conn.addr, &conn.addrlen);
    if(n == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            printf("timeout waiting for server response\n");
            return 1;
        } else {
            exit(1);
        }
    }
    buffer[n] = '\0';

    char response[4];

    if(sscanf(buffer, "RRM %s", response) == 1){
        if(strcmp(response, "OK") == 0){
            printf("successful removal\n");
        } else if(strcmp(response, "NLG") == 0){
            printf("user not logged in\n");
        } else if(strcmp(response, "UNR") == 0){
            printf("unknown user\n");
        } else if(strcmp(response, "WRP") == 0){
            printf("wrong password\n");
        } else if(strcmp(response, "NOK") == 0){                                
            printf("resource not found\n");                     
        }
    } else {
        printf("unexpected server response\n");
    }
    return 0; 
}

int list_files(connection conn, struct addrinfo *res){
    char buffer[LIST_BUFFER];
    ssize_t n;

    snprintf(buffer, sizeof(buffer), "LST\n");

    if (sendto(conn.fd, buffer, strlen(buffer), 0, res->ai_addr, res->ai_addrlen) == -1) exit(1);

    conn.addrlen = sizeof(conn.addr);
    n = recvfrom(conn.fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&conn.addr, &conn.addrlen);
    if(n == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            printf("timeout waiting for server response\n");
            return 1;
        } else {
            exit(1);
        }
    }
    buffer[n] = '\0';

    char response[4];

    if(sscanf(buffer, "RLS %s", response) == 1){
        if (strcmp(response, "NOK") == 0) {
            printf("no published resources\n");
        }
        else if (strcmp(response, "OK") == 0) {
            char *ptr = buffer + 6;
            char filename[MAX_FILENAME];
            int count = 0;
            printf("List of published resources:\n");
        
            int bytes_read;
            while (sscanf(ptr, "%s %n", filename, &bytes_read) == 1) {
                count++;
                printf("%d. %s\n", count, filename);
                ptr += bytes_read;
            }
        }
    } else {
        printf("unexpected server response\n");
    }
    return 0;
}


int list_versions(const char *ip, const char *port, const char *filename) {
    char message[MAX_BUFFER];

    if(!verify_filename(filename)) return 1;

    int tcp_fd = server_connect_TCP(ip, port);

    snprintf(message, sizeof(message), "VRS %s\n", filename);
    write(tcp_fd, message, strlen(message));

    if(read_list_versions(tcp_fd) == 1) printf("error\n");

    close(tcp_fd);
    return 0;
}

int read_list_versions(int tcp_fd) {
    char buffer[MAX_BUFFER];
    char c;
    int n;

    n = read(tcp_fd, buffer, 7);
    if (n == -1) return 1; 
    buffer[n] = '\0';

    char status[4];

    if(sscanf(buffer, "RVR %s", status) != 1){
        printf("unexpected server response\n");
        return 0;
    }

    if (strcmp(status, "OK") == 0) {
        printf("List of peers available:\n");
        PeerInfo peer;
        int count = 0;
        int buf_idx = 0; 

        while (1) {
            n = read(tcp_fd, &c, 1);
            if (n == -1) return 1;

            if (n == 0 || c == '\n') {
                break;
            }

            if (buf_idx < MAX_BUFFER - 1) {
                buffer[buf_idx++] = c;
                buffer[buf_idx] = '\0';
            }

            int chars_read = 0;
            if (sscanf(buffer, "%s %ld %s %s %s%n", peer.uid, &peer.fsize, peer.label, 
                    peer.pub_time, peer.availability, &chars_read) == 5 && strlen(peer.availability) == 3) {
                
                if(count != 0) printf("\n");
                count++;
                printf("%d.\n", count);
                printf("Peer UID: %s\n", peer.uid);
                printf("File Size: %ld bytes\n", peer.fsize);
                printf("Label: %s\n", peer.label);
                    
                int year, month, day, hour, min, sec;
                sscanf(peer.pub_time, "%4d%2d%2d-%2d%2d%2d", &year, &month, &day, &hour, &min, &sec);
                printf("Publication Time: %04d-%02d-%02d %02d:%02d:%02d\n", year, month, day, hour, min, sec);
                    
                if (strcmp(peer.availability, "AVL") == 0) {
                    printf("Availability: Available\n");
                } else {
                    printf("Availability: Not Available\n");
                }
                buf_idx = 0;
                buffer[buf_idx] = '\0';
            }
        }

    } else if (strcmp(status, "NOK") == 0){
        printf("no peer available for such resource\n"); 

    } else if(strcmp(status, "ERR") == 0){
        printf("error");
    }

    return 0;
}

int where_command(connection conn, struct addrinfo *res, const char *filename, const char *user_uid, char *user_ip, char *user_port) {
    char buffer[MAX_BUFFER];
    ssize_t n;

    if(!verify_filename(filename) && !verify_uid(user_uid)) return 1;

    snprintf(buffer, sizeof(buffer), "WHR %s %s\n", filename, user_uid);
    if(sendto(conn.fd, buffer, strlen(buffer), 0, res->ai_addr, res->ai_addrlen) == -1) exit(1);

    conn.addrlen = sizeof(conn.addr);
    n = recvfrom(conn.fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr *)&conn.addr, &conn.addrlen);
    if (n == -1) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            printf("timeout waiting for server response\n");
            return 1;
        } else {
            exit(1);
        }
    }
    buffer[n] = '\0';

    char response[4];
    char ip[16];
    char port[6];
    n = sscanf(buffer, "RWH %s %s %s", response, ip, port);
    printf("ip: %s, port: %s\n", ip, port);
    if (n == 3 && strcmp(response, "OK") == 0){
        strcpy(user_ip, ip);
        strcpy(user_port, port);
        printf("file found, you can now download it\n");
        return 0;
    } else if (n == 1 && strcmp(response, "NOK") == 0){
        printf("file unavailable or user not available\n");
        return 1;
    }
    printf("unexpected server response\n");
    return 1;
}

int get_file(const char *filename, char *user_ip, char *user_port) {
    char message[MAX_BUFFER];
    char buffer[MAX_BUFFER];
    char c;
    int n, tcp_fd;

    if(!verify_filename(filename) || !verify_port(atoi(user_port))) return 1;

    if ((tcp_fd = server_connect_TCP(user_ip, user_port)) == -1) {
        printf("error connecting to peer\n");
        return 1;
    }

    printf("connected to peer %s:%s\n", user_ip, user_port);

    snprintf(message, sizeof(message), "GET %s\n", filename);
    write(tcp_fd, message, strlen(message));

    n = read(tcp_fd, buffer, 7);
    if (n == -1) return 1; 
    buffer[n] = '\0';

    char status[4];

    if(sscanf(buffer, "RGT %s", status) != 1){
        printf("unexpected server response\n");
        return 1;
    }

    char *ptr = buffer + 7;

    if (strcmp(status, "OK") == 0) {
        int buf_idx = 0; 

        while (1) {
            n = read(tcp_fd, &c, 1);
            if (n == -1) return 1;

            if (c == ' ') {
                break;
            }

            if (buf_idx < MAX_BUFFER - 1) {
                ptr[buf_idx++] = c;
                ptr[buf_idx] = '\0';
            }
        }

        int fsize;
        int count = 0;
        buf_idx = 0;

        sscanf(ptr, "%d", &fsize);

        printf("file size: %d bytes\n", fsize);

        FILE *file = fopen(filename, "wb");

        if (file == NULL) {
            printf("error opening file for writing\n");
            close(tcp_fd);
            return 1;
        }

        while (count < fsize) {
            n = read(tcp_fd, &c, 1);
            if (n == -1) return 1;
            fwrite(&c, 1, 1, file);
            count++;
        }

        fclose(file);
        printf("file downloaded successfully\n");
        close(tcp_fd);
        return 0;

    } else if (strcmp(status, "NOK") == 0) {
        printf("file not found on the peer\n");
    } else {
        printf("unexpected server response\n");
    }

    close(tcp_fd);
    return 1;
}


ssize_t write_all(int fd, const void *buf, size_t count) {
    size_t total = 0;
    const char *ptr = (const char *)buf;
    while (total < count) {
        ssize_t n = write(fd, ptr + total, count - total);
        if (n <= 0) {
            if (n < 0 && errno == EINTR) continue;
            return -1;
        }
        total += (size_t)n;
    }
    return (ssize_t)total;
}

void handle_peer_get(int client_fd) {
    char req[128];
    size_t idx = 0;
    char ch;

    while (idx < sizeof(req) - 1) {
        ssize_t n = read(client_fd, &ch, 1);
        if (n <= 0) return; 
        req[idx++] = ch;
        if (ch == '\n') break;
    }
    req[idx] = '\0';

    // Validate exact syntax: "GET <filename>\n" with no extra tokens
    char cmd[16], filename[32], extra[4];
    int parsed = sscanf(req, "%15s %31s %3s", cmd, filename, extra);

    if (req[idx - 1] != '\n' || parsed != 2 || strcmp(cmd, "GET") != 0 || !verify_filename(filename)) {
        write_all(client_fd, "RGT ERR\n", 8);
        return;
    }

    // Check if file exists and check size (max 10,000,000 bytes)
    struct stat st;
    if (stat(filename, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size > 10000000) {
        write_all(client_fd, "RGT NOK\n", 8);
        return;
    }

    FILE *fp = fopen(filename, "rb");
    if (!fp) {
        write_all(client_fd, "RGT NOK\n", 8);
        return;
    }

    // Send header: "RGT OK <Fsize> "
    char header[64];
    int header_len = snprintf(header, sizeof(header), "RGT OK %ld ", (long)st.st_size);
    if (write_all(client_fd, header, (size_t)header_len) < 0) {
        fclose(fp);
        return;
    }

    // Stream binary file data (<Fdata>)
    char file_buf[4096];
    size_t bytes_read;
    while ((bytes_read = fread(file_buf, 1, sizeof(file_buf), fp)) > 0) {
        if (write_all(client_fd, file_buf, bytes_read) < 0) {
            fclose(fp);
            return;
        }
    }
    fclose(fp);

    // Trailing newline required by protocol: "RGT status [Fsize Fdata]\n"
    write_all(client_fd, "\n", 1);
}