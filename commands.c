#include "commands.h"
#include "common.h"
#include "validators.h"

void handle_login(int num_args, const char *arg1, const char *arg2) {
    if (num_args != 3) { 
        printf("Invalid command. Usage: login UID password\n"); return; 
    } 
    if (is_loggedin()) { 
        printf("User already logged in!\n"); return; 
    } 

    strncpy(UID, arg1, sizeof(UID) - 1); UID[sizeof(UID) - 1] = '\0'; 
    strncpy(password, arg2, sizeof(password) - 1); password[sizeof(password) - 1] = '\0'; 
     
    if (!is_valid_uid(UID) || !is_valid_password(password)) { 
        printf("Invalid UID or password format\n"); 
        memset(UID, 0, sizeof(UID)); memset(password, 0, sizeof(password)); 
        return; 
    } 

    snprintf(msg, sizeof(msg), "LIN %s %s %s\n", UID, password, peerport); 
    if (debug) printf("Sending: %s", msg); 

    n = sendto(fd, msg, strlen(msg), 0, res->ai_addr, res->ai_addrlen); 
    if (n == -1) exit(1); 

    addrlen = sizeof(addr); 
    n = recvfrom(fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr*)&addr, &addrlen); 
    if (n == -1) exit(1); 
    buffer[n] = '\0'; 
    if (debug) printf("Received: %s\n", buffer); 

    sscanf(buffer, "%*s %s", status); 
    if (strcmp(status, "OK") == 0) { printf("Login successful!\n"); } 
    else if (strcmp(status, "NOK") == 0) {  
        printf("Invalid password!\n");  
        memset(UID, 0, sizeof(UID)); memset(password, 0, sizeof(password)); 
    } 
    else if (strcmp(status, "REG") == 0) { printf("User has been registered successfully!\n"); } 
    else { 
        memset(UID, 0, sizeof(UID)); memset(password, 0, sizeof(password)); 
    }
}

void handle_unregister(int num_args) {
    if (num_args != 1) { 
        printf("Invalid command. Usage: unregister\n"); return; 
    } 
    if (!is_loggedin()) { 
        printf("User not logged in!\n"); return; 
    } 

    snprintf(msg, sizeof(msg), "UNR %s %s\n", UID, password); 
    if (debug) printf("Sending: %s", msg); 

    n = sendto(fd, msg, strlen(msg), 0, res->ai_addr, res->ai_addrlen); 
    if (n == -1) exit(1); 

    addrlen = sizeof(addr); 
    n = recvfrom(fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr*)&addr, &addrlen); 
    if (n == -1) exit(1); 
    buffer[n] = '\0'; 
    if (debug) printf("Received: %s\n", buffer); 

    memset(UID, 0, sizeof(UID)); memset(password, 0, sizeof(password)); 
    sscanf(buffer, "%*s %s", status); 
    if (strcmp(status, "OK") == 0) { printf("Unregister successful!\n"); } 
    else if (strcmp(status, "NOK") == 0) { printf("User not logged in!\n"); } 
    else if (strcmp(status, "UNR") == 0) { printf("User not registered!\n"); } 
    else if (strcmp(status, "WRP") == 0) { printf("Wrong password!\n"); }
}

void handle_logout(int num_args) {
    if (num_args != 1) { 
        printf("Invalid command. Usage: logout\n"); return; 
    } 
    if (!is_loggedin()) { 
        printf("User not logged in!\n"); return; 
    } 

    snprintf(msg, sizeof(msg), "LOU %s %s\n", UID, password); 
    if (debug) printf("Sending: %s", msg); 

    n = sendto(fd, msg, strlen(msg), 0, res->ai_addr, res->ai_addrlen); 
    if (n == -1) exit(1); 

    addrlen = sizeof(addr); 
    n = recvfrom(fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr*)&addr, &addrlen); 
    if (n == -1) exit(1); 
    buffer[n] = '\0'; 

    memset(UID, 0, sizeof(UID)); memset(password, 0, sizeof(password)); 
    if (debug) printf("Received: %s\n", buffer); 

    sscanf(buffer, "%*s %s", status); 
    if (strcmp(status, "OK") == 0) { printf("Logout successful!\n"); } 
    else if (strcmp(status, "NLG") == 0) { printf("User not logged in!\n"); } 
    else if (strcmp(status, "UNR") == 0) { printf("User not registered!\n"); } 
    else if (strcmp(status, "WRP") == 0) { printf("Invalid password!\n"); }
}

void handle_publish(int num_args, const char *arg1, const char *arg2) {
    if (num_args != 3) {
        printf("Invalid command. Usage: publish filename label\n"); return;
    }
    if (!is_loggedin()) {
        printf("User not logged in!\n"); return;
    }
    
    const char *filename = arg1;
    const char *label = arg2;
    
    if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); return; }
    if (!is_valid_label(label)) { printf("Invalid label format\n"); return; }
    
    long long fsize = get_file_size(filename);
    if (fsize == -1) { printf("File does not exist or cannot be read locally\n"); return; }
    if (fsize > 10000000) { printf("File size exceeds 10MB limit\n"); return; }
    
    snprintf(msg, sizeof(msg), "PUB %s %s %s %lld %s\n", UID, password, filename, fsize, label);
    if (debug) printf("Sending: %s", msg);

    n = sendto(fd, msg, strlen(msg), 0, res->ai_addr, res->ai_addrlen);
    if (n == -1) exit(1);
    
    addrlen = sizeof(addr);
    n = recvfrom(fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr*)&addr, &addrlen);
    if (n == -1) exit(1);
    buffer[n] = '\0';
    if (debug) printf("Received: %s", buffer);
    
    if (sscanf(buffer, "RPB %7s", status) == 1) {
        if (strcmp(status, "OK") == 0) { printf("Resource published successfully!\n"); }
        else if (strcmp(status, "NLG") == 0) { printf("User not logged in!\n"); }
        else if (strcmp(status, "UNR") == 0) { printf("User not registered!\n"); }
        else if (strcmp(status, "WRP") == 0) { printf("Invalid password!\n"); }
        else if (strcmp(status, "NOK") == 0) { printf("Unsuccessful publication!\n"); }
        else { printf("Unexpected response from server!\n"); }
    }
}

void handle_remove(int num_args, const char *arg1) {
    if (num_args != 2) {
        printf("Invalid command. Usage: remove filename\n"); return;
    }
    if (!is_loggedin()) {
        printf("User not logged in!\n"); return;
    }
    const char *filename = arg1;
    if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); return; }
    
    snprintf(msg, sizeof(msg), "REM %s %s %s\n", UID, password, filename);
    if (debug) printf("Sending: %s", msg);

    n = sendto(fd, msg, strlen(msg), 0, res->ai_addr, res->ai_addrlen);
    if (n == -1) exit(1);
    
    addrlen = sizeof(addr);
    n = recvfrom(fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr*)&addr, &addrlen);
    if (n == -1) exit(1);
    buffer[n] = '\0';
    if (debug) printf("Received: %s", buffer);
    
    if (sscanf(buffer, "RRM %7s", status) == 1) {
        if (strcmp(status, "OK") == 0) { printf("Resource removed successfully!\n"); }
        else if (strcmp(status, "NLG") == 0) { printf("User not logged in!\n"); }
        else if (strcmp(status, "UNR") == 0) { printf("User not registered!\n"); }
        else if (strcmp(status, "WRP") == 0) { printf("Invalid password!\n"); }
        else if (strcmp(status, "NOK") == 0) { printf("Resource not found!\n"); }
        else { printf("Unexpected response from server!\n"); }
    }
}

void handle_list(int num_args) {
    if (num_args != 1) {
        printf("Invalid command. Usage: list\n"); return;
    }
    snprintf(msg, sizeof(msg), "LST\n");
    if (debug) printf("Sending: %s", msg);

    n = sendto(fd, msg, strlen(msg), 0, res->ai_addr, res->ai_addrlen);
    if (n == -1) exit(1);
    
    addrlen = sizeof(addr);
    n = recvfrom(fd, buffer, sizeof(buffer) - 1, 0, (struct sockaddr*)&addr, &addrlen);
    if (n == -1) exit(1);
    buffer[n] = '\0';
    if (debug) printf("Received: %s", buffer);
    
    int offset = 0;
    if (sscanf(buffer, "RLS %7s%n", status, &offset) == 1) {
        if (strcmp(status, "OK") == 0) {
            printf("Available resources:\n");
            char *ptr = buffer + offset;
            char *token = strtok(ptr, " \n");
            while (token != NULL) {
                printf(" - %s\n", token);
                token = strtok(NULL, " \n");
            }
        } else if (strcmp(status, "NOK") == 0) {
            printf("No resources are currently known.\n");
        } else {
            printf("Unexpected response from server!\n");
        }
    }
}

void handle_versions(int num_args, const char *arg1) {
    if (num_args != 2) {
        printf("Invalid command. Usage: versions filename\n"); return;
    }
    const char *filename = arg1;
    if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); return; }

    int tcp_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (tcp_fd == -1) { perror("socket"); return; }

    struct addrinfo tcp_hints, *tcp_res;
    memset(&tcp_hints, 0, sizeof(tcp_hints));
    tcp_hints.ai_family = AF_INET;
    tcp_hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(dsip, dsport, &tcp_hints, &tcp_res) != 0) {
        printf("Failed to resolve DS address for TCP\n");
        close(tcp_fd); return;
    }

    if (connect(tcp_fd, tcp_res->ai_addr, tcp_res->ai_addrlen) == -1) {
        printf("Failed to connect to DS\n");
        freeaddrinfo(tcp_res); close(tcp_fd); return;
    }
    freeaddrinfo(tcp_res);

    char vmsg[64];
    snprintf(vmsg, sizeof(vmsg), "VRS %s\n", filename);
    if (debug) printf("Sending TCP: %s", vmsg);

    ssize_t left = strlen(vmsg);
    ssize_t written = 0;
    while (left > 0) {
        ssize_t n_written = write(tcp_fd, vmsg + written, left);
        if (n_written <= 0) break;
        written += n_written;
        left -= n_written;
    }

    char vbuf[8192];
    memset(vbuf, 0, sizeof(vbuf));
    ssize_t total_read = 0;
    while (total_read < sizeof(vbuf) - 1) {
        ssize_t n_read = read(tcp_fd, vbuf + total_read, sizeof(vbuf) - 1 - total_read);
        if (n_read <= 0) break;
        total_read += n_read;
        if (memchr(vbuf, '\n', total_read) != NULL) break;
    }
    vbuf[total_read] = '\0';
    close(tcp_fd);

    if (debug) printf("Received TCP: %s", vbuf);

    int offset = 0;
    if (sscanf(vbuf, "RVR %7s%n", status, &offset) == 1) {
        if (strcmp(status, "OK") == 0) {
            printf("Available versions for '%s':\n", filename);
            char *ptr = vbuf + offset;
            char *token = strtok(ptr, " \n");
            while (token != NULL) {
                char *uid_tok = token;
                char *fsize_tok = strtok(NULL, " \n");
                char *label_tok = strtok(NULL, " \n");
                char *pub_tok = strtok(NULL, " \n");
                char *avail_tok = strtok(NULL, " \n");

                if (uid_tok && fsize_tok && label_tok && pub_tok && avail_tok) {
                    printf(" - User: %s, Size: %s bytes, Label: %s, Published: %s, Status: %s\n",
                           uid_tok, fsize_tok, label_tok, pub_tok, avail_tok);
                } else {
                    break;
                }
                token = strtok(NULL, " \n");
            }
        } else if (strcmp(status, "NOK") == 0) {
            printf("No available peers for '%s'\n", filename);
        } else {
            printf("Unexpected response from server or error (ERR)!\n");
        }
    }
}