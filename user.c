#define _POSIX_C_SOURCE 200112L 

#include <stdio.h> 
#include <unistd.h> 
#include <stdlib.h> 
#include <string.h> 
#include <ctype.h> 
#include <signal.h> 
#include <sys/types.h> 
#include <sys/socket.h> 
#include <netinet/in.h> 
#include <arpa/inet.h> 
#include <netdb.h> 
#include <sys/stat.h>

int fd, errcode; 
ssize_t n; 
socklen_t addrlen; 
struct addrinfo hints, *res; 
struct sockaddr_in addr; 
char buffer[4096];

int debug = 0; 

char peerport[6] = "58001"; 
char dsip[16] = "193.136.138.142"; 
char dsport[6] = "59000"; 
char UID[7]; 
char password[9]; 
char msg[128];
char status[8]; 

int is_loggedin() { 
    return strlen(UID) == 6 && strlen(password) == 8; 
} 

int is_valid_uid(const char *uid) { 
    if (strlen(uid) != 6) return 0; 
    for (int i = 0; i < 6; i++) { 
        if (!isdigit((unsigned char)uid[i])) return 0; 
    } 
    return 1; 
} 

int is_valid_password(const char *password) { 
    if (strlen(password) != 8) return 0; 
    for (int i = 0; i < 8; i++) { 
        if (!isalnum((unsigned char)password[i])) return 0; 
    } 
    return 1; 
} 

int is_valid_ip(const char *ip) { 
    if (ip == NULL) return 0; 
    int num = 0, dots = 0, chars = 0; 
    while (*ip != '\0') { 
        if (*ip == '.') { 
            dots++; 
            if (chars == 0 || dots > 3) return 0;  
            chars = 0; num = 0; 
        } else if (isdigit((unsigned char)*ip)) { 
            if (chars == 1 && num == 0) return 0;  
            num = num * 10 + (*ip - '0'); 
            if (num > 255) return 0;  
            chars++; 
        } else { 
            return 0;  
        } 
        ip++; 
    } 
    if (chars == 0 || dots != 3) return 0; 
    return 1; 
} 

int is_valid_port(const char *port) { 
    int p = atoi(port); 
    return p > 0 && p < 65536; 
} 

int is_valid_filename(const char *filename) {
    if (filename == NULL) return 0;
    int len = strlen(filename);
    if (len < 5 || len > 24) return 0;
    
    const char *dot = strrchr(filename, '.');
    if (dot == NULL) return 0;
    if (strlen(dot) != 4) return 0;
    
    int base_len = dot - filename;
    if (base_len < 1 || base_len > 20) return 0;
    
    for (int i = 0; i < base_len; i++) {
        if (!isalnum((unsigned char)filename[i]) && filename[i] != '-' && filename[i] != '_') return 0;
    }
    for (int i = 1; i <= 3; i++) {
        if (!isalnum((unsigned char)dot[i])) return 0;
    }
    return 1;
}

int is_valid_label(const char *label) {
    if (label == NULL) return 0;
    int len = strlen(label);
    if (len < 1 || len > 20) return 0;
    for (int i = 0; i < len; i++) {
        if (!isalnum((unsigned char)label[i]) && label[i] != '_') return 0;
    }
    return 1;
}

long long get_file_size(const char *filename) {
    struct stat st;
    if (stat(filename, &st) == 0) {
        if (S_ISREG(st.st_mode)) {
            return (long long)st.st_size;
        }
    }
    return -1;
}

int main(int argc, char *argv[]) { 
    signal(SIGPIPE, SIG_IGN);  

    if (argc < 3 || argc > 7) { 
        printf("Usage: ./user -m peerport [-n DSIP] [-p DSport]\n"); 
        exit(1); 
    } 
    for (int i = 1; i < argc; i++) { 
        if (strcmp(argv[i], "-m") == 0) strcpy(peerport, argv[i+1]); 
        if (strcmp(argv[i], "-n") == 0) strcpy(dsip, argv[i+1]); 
        if (strcmp(argv[i], "-p") == 0) strcpy(dsport, argv[i+1]); 
    } 

    if (!is_valid_port(peerport)) { printf("Invalid peer port number\n"); exit(1); } 
    if (!is_valid_ip(dsip)) { printf("Invalid DS IP address\n"); exit(1); } 
    if (!is_valid_port(dsport)) { printf("Invalid DS port number\n"); exit(1); } 

    if (debug) { printf("Using:\nPeer Port: %s\nDS IP: %s\nDS Port: %s\n", peerport, dsip, dsport); } 

    fd = socket(AF_INET, SOCK_DGRAM, 0); 
    if (fd == -1) { exit(1); } 

    memset(&hints, 0, sizeof(hints)); 
    hints.ai_family = AF_INET; 
    hints.ai_socktype = SOCK_DGRAM; 

    errcode = getaddrinfo(dsip, dsport, &hints, &res); 
    if (errcode != 0) { exit(1); } 

    char input_line[256]; 
    char temp_cmd[128], arg1[128], arg2[128], extra[128]; 

    while (1) { 
        if (fgets(input_line, sizeof(input_line), stdin) == NULL) break; 
        int num_args = sscanf(input_line, "%s %s %s %s", temp_cmd, arg1, arg2, extra); 
        if (num_args <= 0) continue; 

        if (strcmp(temp_cmd, "login") == 0) { 
            if (num_args != 3) { 
                printf("Invalid command. Usage: login UID password\n"); continue; 
            } 
            if (is_loggedin()) { 
                printf("User already logged in!\n"); continue; 
            } 

            strncpy(UID, arg1, sizeof(UID) - 1); UID[sizeof(UID) - 1] = '\0'; 
            strncpy(password, arg2, sizeof(password) - 1); password[sizeof(password) - 1] = '\0'; 
             
            if (!is_valid_uid(UID) || !is_valid_password(password)) { 
                printf("Invalid UID or password format\n"); 
                memset(UID, 0, sizeof(UID)); memset(password, 0, sizeof(password)); 
                continue; 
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

        } else if (strcmp(temp_cmd, "unregister") == 0) { 
            if (num_args != 1) { 
                printf("Invalid command. Usage: unregister\n"); continue; 
            } 
            if (!is_loggedin()) { 
                printf("User not logged in!\n"); continue; 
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

        } else if (strcmp(temp_cmd, "logout") == 0) { 
            if (num_args != 1) { 
                printf("Invalid command. Usage: logout\n"); continue; 
            } 
            if (!is_loggedin()) { 
                printf("User not logged in!\n"); continue; 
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

        } else if (strcmp(temp_cmd, "publish") == 0) {
            if (num_args != 3) {
                printf("Invalid command. Usage: publish filename label\n"); continue;
            }
            if (!is_loggedin()) {
                printf("User not logged in!\n"); continue;
            }
            
            char *filename = arg1;
            char *label = arg2;
            
            if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); continue; }
            if (!is_valid_label(label)) { printf("Invalid label format\n"); continue; }
            
            long long fsize = get_file_size(filename);
            if (fsize == -1) { printf("File does not exist or cannot be read locally\n"); continue; }
            if (fsize > 10000000) { printf("File size exceeds 10MB limit\n"); continue; }
            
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

        } else if (strcmp(temp_cmd, "remove") == 0) {
            if (num_args != 2) {
                printf("Invalid command. Usage: remove filename\n"); continue;
            }
            if (!is_loggedin()) {
                printf("User not logged in!\n"); continue;
            }
            char *filename = arg1;
            if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); continue; }
            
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

        } else if (strcmp(temp_cmd, "list") == 0) {
            if (num_args != 1) {
                printf("Invalid command. Usage: list\n"); continue;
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

        } else if (strcmp(temp_cmd, "versions") == 0) {
            if (num_args != 2) {
                printf("Invalid command. Usage: versions filename\n"); continue;
            }
            char *filename = arg1;
            if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); continue; }

            int tcp_fd = socket(AF_INET, SOCK_STREAM, 0);
            if (tcp_fd == -1) { perror("socket"); continue; }

            struct addrinfo tcp_hints, *tcp_res;
            memset(&tcp_hints, 0, sizeof(tcp_hints));
            tcp_hints.ai_family = AF_INET;
            tcp_hints.ai_socktype = SOCK_STREAM;

            if (getaddrinfo(dsip, dsport, &tcp_hints, &tcp_res) != 0) {
                printf("Failed to resolve DS address for TCP\n");
                close(tcp_fd); continue;
            }

            if (connect(tcp_fd, tcp_res->ai_addr, tcp_res->ai_addrlen) == -1) {
                printf("Failed to connect to DS\n");
                freeaddrinfo(tcp_res); close(tcp_fd); continue;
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

            char vbuf[8192]; // Buffer longo e exclusivo para iterar a resposta TCP
            memset(vbuf, 0, sizeof(vbuf));
            ssize_t total_read = 0;
            while (total_read < sizeof(vbuf) - 1) {
                ssize_t n_read = read(tcp_fd, vbuf + total_read, sizeof(vbuf) - 1 - total_read);
                if (n_read <= 0) break;
                total_read += n_read;
                if (memchr(vbuf, '\n', total_read) != NULL) break; // Terminou de transferir tudo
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

        } else if (strcmp(temp_cmd, "exit") == 0) { 
            if (num_args != 1) { 
                printf("Invalid command. Usage: exit\n"); continue; 
            } 
            if (is_loggedin()) { 
                printf("Please logout before exiting!\n"); continue; 
            } 
            printf("Exiting...\n"); 
            freeaddrinfo(res); 
            close(fd); 
            exit(0); 

        } else { 
            printf("Invalid command\n"); 
        } 
    } 

    freeaddrinfo(res); 
    close(fd); 
    return 0; 
}
