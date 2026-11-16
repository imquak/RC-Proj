#include "common.h"
#include "validators.h"
#include "commands.h"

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
            handle_login(num_args, arg1, arg2);
        } else if (strcmp(temp_cmd, "unregister") == 0) { 
            handle_unregister(num_args);
        } else if (strcmp(temp_cmd, "logout") == 0) { 
            handle_logout(num_args);
        } else if (strcmp(temp_cmd, "publish") == 0) {
            handle_publish(num_args, arg1, arg2);
        } else if (strcmp(temp_cmd, "remove") == 0) {
            handle_remove(num_args, arg1);
        } else if (strcmp(temp_cmd, "list") == 0) {
            handle_list(num_args);
        } else if (strcmp(temp_cmd, "versions") == 0) {
            handle_versions(num_args, arg1);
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