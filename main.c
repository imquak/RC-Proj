#include "common.h"
#include "validators.h"
#include "commands.h"
#include "peer.h"

int fd = -1;
int listen_fd = -1;
struct addrinfo *res = NULL;

int debug = 0;  // alterar para 1 para ativar modo debug

char peerport[6] = "";
char dsip[16] = "193.136.138.142";
char dsport[6] = "59000";
char UID[7] = "";
char password[9] = "";

static void usage(void) {
    printf("Usage: ./user -m peerport [-n DSIP] [-p DSport]\n");
    exit(1);
}

static void copy_arg(char *dst, size_t size, const char *src) {
    if (strlen(src) >= size) {
        usage();
    }
    strcpy(dst, src);
}

static void parse_args(int argc, char *argv[]) {
    int has_m = 0;

    for (int i = 1; i < argc; i++) {
        if (i + 1 >= argc) {
            usage();
        }
        if (strcmp(argv[i], "-m") == 0) {
            copy_arg(peerport, sizeof(peerport), argv[i + 1]);
            has_m = 1;
        } else if (strcmp(argv[i], "-n") == 0) {
            copy_arg(dsip, sizeof(dsip), argv[i + 1]);
        } else if (strcmp(argv[i], "-p") == 0) {
            copy_arg(dsport, sizeof(dsport), argv[i + 1]);
        } else {
            usage();
        }
        i++;
    }

    if (!has_m) {
        usage();
    }
}

static void cleanup(void) {
    if (res != NULL) {
        freeaddrinfo(res);
    }
    if (fd != -1) {
        close(fd);
    }
    if (listen_fd != -1) {
        close(listen_fd);
    }
}

static int process_command(char *input_line) {
    char cmd[128] = "";
    char arg1[128] = "";
    char arg2[128] = "";
    char extra[128] = "";

    int num_args = sscanf(input_line, "%127s %127s %127s %127s", cmd, arg1, arg2, extra);
    if (num_args <= 0) {
        return 0;
    }

    if (strcmp(cmd, "login") == 0) {
        handle_login(num_args, arg1, arg2);
    } else if (strcmp(cmd, "unregister") == 0) {
        handle_unregister(num_args);
    } else if (strcmp(cmd, "logout") == 0) {
        handle_logout(num_args);
    } else if (strcmp(cmd, "publish") == 0) {
        handle_publish(num_args, arg1, arg2);
    } else if (strcmp(cmd, "remove") == 0) {
        handle_remove(num_args, arg1);
    } else if (strcmp(cmd, "list") == 0) {
        handle_list(num_args);
    } else if (strcmp(cmd, "versions") == 0) {
        handle_versions(num_args, arg1);
    } else if (strcmp(cmd, "get") == 0) {
        handle_get(num_args, arg1);
    } else if (strcmp(cmd, "exit") == 0) {
        if (num_args != 1) {
            printf("Invalid command. Usage: exit\n");
            return 0;
        }
        if (is_loggedin()) {
            printf("Please logout before exiting!\n");
            return 0;
        }
        printf("Exiting...\n");
        return 1;
    } else {
        printf("Invalid command\n");
    }

    return 0;
}

int main(int argc, char *argv[]) {
    // ignorar SIGPIPE e SIGCHLD (evitar processos zombies)
    signal(SIGPIPE, SIG_IGN);
    signal(SIGCHLD, SIG_IGN);

    parse_args(argc, argv);

    if (!is_valid_port(peerport)) {
        printf("Invalid peer port number\n");
        exit(1);
    }
    if (!is_valid_ip(dsip)) {
        printf("Invalid DS IP address\n");
        exit(1);
    }
    if (!is_valid_port(dsport)) {
        printf("Invalid DS port number\n");
        exit(1);
    }

    if (debug) {
        printf("Using:\nPeer Port: %s\nDS IP: %s\nDS Port: %s\n", peerport, dsip, dsport);
    }

    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd == -1) {
        perror("socket");
        exit(1);
    }

    struct timeval tv = { UDP_TIMEOUT_SEC, 0 };
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    if (getaddrinfo(dsip, dsport, &hints, &res) != 0) {
        printf("Could not resolve DS address\n");
        cleanup();
        exit(1);
    }

    listen_fd = setup_peer_server(peerport);
    if (listen_fd == -1) {
        printf("Could not open peer TCP server on port %s\n", peerport);
        cleanup();
        exit(1);
    }

    printf("Peer server listening on TCP port %s.\n", peerport);

    char input_line[1024];
    int running = 1;

    while (running) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(STDIN_FILENO, &rfds);
        FD_SET(listen_fd, &rfds);

        int maxfd = STDIN_FILENO;
        if (listen_fd > maxfd) {
            maxfd = listen_fd;
        }

        int ready = select(maxfd + 1, &rfds, NULL, NULL, NULL);
        if (ready < 0) {
            if (errno == EINTR) {
                continue;
            }
            perror("select");
            break;
        }

        if (FD_ISSET(listen_fd, &rfds)) {
            accept_peer_connection();
        }

        if (FD_ISSET(STDIN_FILENO, &rfds)) {
            if (fgets(input_line, sizeof(input_line), stdin) == NULL) {
                break;
            }
            if (process_command(input_line)) {
                running = 0;
            }
        }
    }

    cleanup();
    return 0;
}
