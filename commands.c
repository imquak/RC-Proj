#include "commands.h"
#include "common.h"
#include "validators.h"
#include "net.h"
#include "peer.h"

/* Buffer para respostas UDP do DS (RLS pode ter até 50 filenames) */
static char reply[4096];

/* Última lista de versões recebida (usada pelo comando get) */
#define MAX_VERSIONS 128
typedef struct {
    char uid[7];
    char avail[4];
} version_t;

static char cached_filename[MAX_FILENAME_LEN + 1] = "";
static version_t cached_versions[MAX_VERSIONS];
static int cached_count = 0;

/* ---------------------------------------------------------------- */

static void clear_session(void) {
    memset(UID, 0, sizeof(UID));
    memset(password, 0, sizeof(password));
}

/* Verifica que a resposta tem a forma "<code> <status>..." e terminada em '\n'.
 * Devolve 1 e preenche st em caso de sucesso; caso contrário informa o utilizador. */
static int parse_reply(const char *msg, const char *code, char *st, size_t st_size) {
    char rcode[8], fmt[16];
    snprintf(fmt, sizeof(fmt), "%%7s %%%zus", st_size - 1);
    if (strchr(msg, '\n') != NULL && sscanf(msg, fmt, rcode, st) == 2 && strcmp(rcode, code) == 0) {
        return 1;
    }
    if (strncmp(msg, "ERR", 3) == 0) printf("The DS rejected the request (ERR).\n");
    else printf("Unexpected response from the DS.\n");
    return 0;
}

/* Mensagem comum para status não reconhecidos (ERR ou outro) */
static void print_bad_status(const char *st) {
    if (strcmp(st, "ERR") == 0) printf("The DS rejected the request (ERR): invalid syntax or values.\n");
    else printf("Unexpected response from the DS (status %s).\n", st);
}

/* ============================ UDP ============================ */

void handle_login(int num_args, const char *arg1, const char *arg2) {
    if (num_args != 3) {
        printf("Invalid command. Usage: login UID password\n"); return;
    }
    if (is_loggedin()) {
        printf("User already logged in!\n"); return;
    }
    if (!is_valid_uid(arg1) || !is_valid_password(arg2)) {
        printf("Invalid UID or password format\n"); return;
    }

    char msg[64], st[8];
    snprintf(msg, sizeof(msg), "LIN %s %s %s\n", arg1, arg2, peerport);
    if (udp_request(msg, reply, sizeof(reply)) < 0) return;
    if (!parse_reply(reply, "RLI", st, sizeof(st))) return;

    if (strcmp(st, "OK") == 0 || strcmp(st, "REG") == 0) {
        /* Só guarda as credenciais depois de o DS aceitar o login */
        strcpy(UID, arg1);
        strcpy(password, arg2);
        if (strcmp(st, "OK") == 0) printf("Login successful!\n");
        else printf("New user registered and logged in!\n");
    }
    else if (strcmp(st, "NOK") == 0) { printf("Incorrect login attempt (wrong password)!\n"); }
    else print_bad_status(st);
}

void handle_unregister(int num_args) {
    if (num_args != 1) {
        printf("Invalid command. Usage: unregister\n"); return;
    }
    if (!is_loggedin()) {
        printf("User not logged in!\n"); return;
    }

    char msg[64], st[8];
    snprintf(msg, sizeof(msg), "UNR %s %s\n", UID, password);
    if (udp_request(msg, reply, sizeof(reply)) < 0) return;
    if (!parse_reply(reply, "RUR", st, sizeof(st))) return;

    if (strcmp(st, "OK") == 0)       { printf("Unregister successful! You have been logged out.\n"); clear_session(); }
    else if (strcmp(st, "NOK") == 0) { printf("Incorrect unregister attempt: user not logged in!\n"); clear_session(); }
    else if (strcmp(st, "UNR") == 0) { printf("Unknown user (not registered)!\n"); clear_session(); }
    else if (strcmp(st, "WRP") == 0) { printf("Incorrect unregister attempt: wrong password!\n"); }
    else print_bad_status(st);
}

void handle_logout(int num_args) {
    if (num_args != 1) {
        printf("Invalid command. Usage: logout\n"); return;
    }
    if (!is_loggedin()) {
        printf("User not logged in!\n"); return;
    }

    char msg[64], st[8];
    snprintf(msg, sizeof(msg), "LOU %s %s\n", UID, password);
    if (udp_request(msg, reply, sizeof(reply)) < 0) return;
    if (!parse_reply(reply, "RLO", st, sizeof(st))) return;

    if (strcmp(st, "OK") == 0)       { printf("Logout successful!\n"); clear_session(); }
    else if (strcmp(st, "NLG") == 0) { printf("User not logged in!\n"); clear_session(); }
    else if (strcmp(st, "UNR") == 0) { printf("Unknown user (not registered)!\n"); clear_session(); }
    else if (strcmp(st, "WRP") == 0) { printf("Incorrect password!\n"); }
    else print_bad_status(st);
}

void handle_publish(int num_args, const char *filename, const char *label) {
    if (num_args != 3) {
        printf("Invalid command. Usage: publish filename label\n"); return;
    }
    if (!is_loggedin()) {
        printf("User not logged in!\n"); return;
    }
    if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); return; }
    if (!is_valid_label(label)) { printf("Invalid label format\n"); return; }

    long long fsize = get_file_size(filename);
    if (fsize == -1) { printf("File '%s' does not exist in the local directory\n", filename); return; }
    if (fsize > MAX_FSIZE) { printf("File size exceeds 10MB limit\n"); return; }

    char msg[128], st[8];
    snprintf(msg, sizeof(msg), "PUB %s %s %s %lld %s\n", UID, password, filename, fsize, label);
    if (udp_request(msg, reply, sizeof(reply)) < 0) return;
    if (!parse_reply(reply, "RPB", st, sizeof(st))) return;

    if (strcmp(st, "OK") == 0)       { printf("Resource '%s' (%lld bytes, label %s) published successfully!\n", filename, fsize, label); }
    else if (strcmp(st, "NLG") == 0) { printf("User not logged in!\n"); }
    else if (strcmp(st, "UNR") == 0) { printf("User not registered!\n"); }
    else if (strcmp(st, "WRP") == 0) { printf("Incorrect password!\n"); }
    else if (strcmp(st, "NOK") == 0) { printf("Unsuccessful publication!\n"); }
    else print_bad_status(st);
}

void handle_remove(int num_args, const char *filename) {
    if (num_args != 2) {
        printf("Invalid command. Usage: remove filename\n"); return;
    }
    if (!is_loggedin()) {
        printf("User not logged in!\n"); return;
    }
    if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); return; }

    char msg[128], st[8];
    snprintf(msg, sizeof(msg), "REM %s %s %s\n", UID, password, filename);
    if (udp_request(msg, reply, sizeof(reply)) < 0) return;
    if (!parse_reply(reply, "RRM", st, sizeof(st))) return;

    if (strcmp(st, "OK") == 0)       { printf("Resource '%s' removed successfully!\n", filename); }
    else if (strcmp(st, "NLG") == 0) { printf("User not logged in!\n"); }
    else if (strcmp(st, "UNR") == 0) { printf("User not registered!\n"); }
    else if (strcmp(st, "WRP") == 0) { printf("Incorrect password!\n"); }
    else if (strcmp(st, "NOK") == 0) { printf("Resource not found!\n"); }
    else print_bad_status(st);
}

void handle_list(int num_args) {
    if (num_args != 1) {
        printf("Invalid command. Usage: list\n"); return;
    }

    char st[8];
    if (udp_request("LST\n", reply, sizeof(reply)) < 0) return;
    if (!parse_reply(reply, "RLS", st, sizeof(st))) return;

    if (strcmp(st, "OK") == 0) {
        char *ptr = strstr(reply, "OK") + 2;
        int count = 0;
        printf("Available resources:\n");
        for (char *tok = strtok(ptr, " \n"); tok != NULL; tok = strtok(NULL, " \n")) {
            printf("  %2d. %s\n", ++count, tok);
        }
        if (count == 0) printf("  (empty list)\n");
    }
    else if (strcmp(st, "NOK") == 0) { printf("No resources are currently known.\n"); }
    else print_bad_status(st);
}

/* Pede ao DS (WHR) a localização de uid para filename.
 * Devolve 1 e preenche ip/port se OK, 0 se NOK, -1 em erro. */
static int where_request(const char *filename, const char *uid, char *ip, char *port) {
    char msg[64], st[8];
    snprintf(msg, sizeof(msg), "WHR %s %s\n", filename, uid);
    if (udp_request(msg, reply, sizeof(reply)) < 0) return -1;
    if (!parse_reply(reply, "RWH", st, sizeof(st))) return -1;

    if (strcmp(st, "OK") == 0) {
        if (sscanf(reply, "RWH OK %15s %5s", ip, port) == 2 && is_valid_ip(ip) && is_valid_port(port)) {
            return 1;
        }
        printf("Invalid location received from the DS.\n");
        return -1;
    }
    if (strcmp(st, "NOK") == 0) return 0;
    print_bad_status(st);
    return -1;
}

void handle_where(int num_args, const char *filename, const char *uid) {
    if (num_args != 3) {
        printf("Invalid command. Usage: where filename UID\n"); return;
    }
    if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); return; }
    if (!is_valid_uid(uid)) { printf("Invalid UID format\n"); return; }

    char ip[16], port[6];
    int r = where_request(filename, uid, ip, port);
    if (r == 1) printf("User %s is sharing '%s' at %s:%s\n", uid, filename, ip, port);
    else if (r == 0) printf("User %s is not currently available for '%s'.\n", uid, filename);
}

/* ============================ TCP (DS) ============================ */

/* Pede ao DS a lista de versões (VRS) e guarda-a em cache.
 * Se verbose, mostra-a ao utilizador. Devolve o nº de versões ou -1 em erro. */
static int fetch_versions(const char *filename, int verbose) {
    int sock = tcp_connect(dsip, dsport);
    if (sock == -1) {
        printf("Failed to connect to the DS (TCP)\n");
        return -1;
    }

    char vmsg[64];
    int vlen = snprintf(vmsg, sizeof(vmsg), "VRS %s\n", filename);
    if (debug) printf("Sending TCP: %s", vmsg);
    if (write_all(sock, vmsg, (size_t)vlen) == -1) {
        printf("Failed to send request to the DS\n");
        close(sock); return -1;
    }

    static char vbuf[16384];
    ssize_t total = read_line(sock, vbuf, sizeof(vbuf));
    close(sock);
    if (debug) printf("Received TCP: %s\n", vbuf);
    if (total < 0) {
        printf("Incomplete or invalid response from the DS\n");
        return -1;
    }

    char st[8];
    if (!parse_reply(vbuf, "RVR", st, sizeof(st))) return -1;

    if (strcmp(st, "NOK") == 0) {
        if (verbose) printf("No peers are offering '%s'.\n", filename);
        strcpy(cached_filename, filename);
        cached_count = 0;
        return 0;
    }
    if (strcmp(st, "OK") != 0) { print_bad_status(st); return -1; }

    /* Cada entrada: UID Fsize label publication_time availability.
     * publication_time pode conter espaços (ex.: data e hora), por isso
     * consideramos que termina no token AVL/NAV. */
    int count = 0;
    char *ptr = strstr(vbuf, "OK") + 2;
    if (verbose) printf("Versions of '%s':\n", filename);

    char *uid = strtok(ptr, " \n");
    while (uid != NULL) {
        char *fsize = strtok(NULL, " \n");
        char *label = strtok(NULL, " \n");
        char ptime[64] = "";
        char *avail = NULL;
        char *t;
        while ((t = strtok(NULL, " \n")) != NULL) {
            if (strcmp(t, "AVL") == 0 || strcmp(t, "NAV") == 0) { avail = t; break; }
            if (ptime[0] != '\0') strncat(ptime, " ", sizeof(ptime) - strlen(ptime) - 1);
            strncat(ptime, t, sizeof(ptime) - strlen(ptime) - 1);
        }
        if (fsize == NULL || label == NULL || avail == NULL || !is_valid_uid(uid)) {
            printf("Malformed entry in the response from the DS\n");
            break;
        }

        if (verbose) {
            printf("  %2d. User %s | %s bytes | label: %s | published: %s | %s\n",
                   count + 1, uid, fsize, label, ptime,
                   strcmp(avail, "AVL") == 0 ? "available" : "not available");
        }
        if (count < MAX_VERSIONS) {
            strcpy(cached_versions[count].uid, uid);
            strcpy(cached_versions[count].avail, avail);
        }
        count++;
        uid = strtok(NULL, " \n");
    }

    strcpy(cached_filename, filename);
    cached_count = count < MAX_VERSIONS ? count : MAX_VERSIONS;
    return count;
}

void handle_versions(int num_args, const char *filename) {
    if (num_args != 2) {
        printf("Invalid command. Usage: versions filename\n"); return;
    }
    if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); return; }
    fetch_versions(filename, 1);
}

/* ============================ TCP (peer) ============================ */

void handle_get(int num_args, const char *filename) {
    if (num_args != 2) {
        printf("Invalid command. Usage: get filename\n"); return;
    }
    if (!is_valid_filename(filename)) { printf("Invalid filename format\n"); return; }

    /* Usa os peers obtidos no último "versions filename"; se não houver, pede-os ao DS */
    if (strcmp(cached_filename, filename) != 0) {
        if (fetch_versions(filename, 0) < 0) return;
    }

    int tried = 0;
    for (int i = 0; i < cached_count; i++) {
        version_t *v = &cached_versions[i];
        if (strcmp(v->avail, "AVL") != 0) continue;
        if (is_loggedin() && strcmp(v->uid, UID) == 0) continue;   /* não descarregar de nós próprios */

        /* WHR volta a confirmar a disponibilidade e dá-nos o IP/porto do peer */
        char ip[16], port[6];
        int r = where_request(filename, v->uid, ip, port);
        if (r != 1) continue;

        tried++;
        printf("Downloading '%s' from user %s (%s:%s)...\n", filename, v->uid, ip, port);
        long long size = download_from_peer(ip, port, filename);
        if (size >= 0) {
            printf("Transfer successful! File '%s' (%lld bytes) stored at ./%s\n", filename, size, filename);
            return;
        }
        if (size == -2) printf("Peer %s does not have '%s' available.\n", v->uid, filename);
    }

    if (tried == 0) printf("No available peer is currently offering '%s'.\n", filename);
    else printf("Transfer of '%s' failed.\n", filename);

    /* Força nova consulta ao DS no próximo get */
    cached_filename[0] = '\0';
}
