#include "common.h"
#include "net.h"
#include "peer.h"
#include "validators.h"

/* ===================== Servidor TCP de peers ===================== */

int setup_peer_server(const char *port) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) { perror("socket"); return -1; }

    int yes = 1;
    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in local;
    memset(&local, 0, sizeof(local));
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons((unsigned short)atoi(port));

    if (bind(sock, (struct sockaddr *)&local, sizeof(local)) == -1) {
        perror("bind");
        close(sock);
        return -1;
    }
    if (listen(sock, 5) == -1) {
        perror("listen");
        close(sock);
        return -1;
    }
    return sock;
}

/* Atende um pedido "GET filename\n" de outro peer.
 * Resposta: "RGT OK Fsize Fdata\n", "RGT NOK\n", "RGT ERR\n" ou "ERR\n". */
static void serve_get(int conn) {
    char cmd[8], filename[MAX_FILENAME_LEN + 2];
    char delim;

    /* 1) código do pedido */
    if (read_token(conn, cmd, sizeof(cmd), &delim) < 0 || strcmp(cmd, "GET") != 0 || delim != ' ') {
        write_all(conn, "ERR\n", 4);
        return;
    }
    /* 2) filename, terminado por '\n' */
    if (read_token(conn, filename, sizeof(filename), &delim) < 0 || delim != '\n'
        || !is_valid_filename(filename)) {
        write_all(conn, "RGT ERR\n", 8);
        return;
    }
    if (debug) printf("[peer] GET %s\n", filename);

    long long fsize = get_file_size(filename);
    FILE *fp = (fsize >= 0 && fsize <= MAX_FSIZE) ? fopen(filename, "rb") : NULL;
    if (fp == NULL) {
        write_all(conn, "RGT NOK\n", 8);
        return;
    }

    char header[32];
    int hlen = snprintf(header, sizeof(header), "RGT OK %lld ", fsize);
    if (write_all(conn, header, (size_t)hlen) == -1) { fclose(fp); return; }

    char chunk[8192];
    long long sent = 0;
    size_t r;
    while (sent < fsize && (r = fread(chunk, 1, sizeof(chunk), fp)) > 0) {
        if (write_all(conn, chunk, r) == -1) { fclose(fp); return; }
        sent += (long long)r;
    }
    fclose(fp);
    if (sent == fsize) write_all(conn, "\n", 1);
}

void accept_peer_connection(void) {
    struct sockaddr_in peer;
    socklen_t plen = sizeof(peer);

    int conn = accept(listen_fd, (struct sockaddr *)&peer, &plen);
    if (conn == -1) {
        if (errno != EINTR) perror("accept");
        return;
    }
    if (debug) printf("[peer] Connection from %s:%d\n", inet_ntoa(peer.sin_addr), ntohs(peer.sin_port));

    pid_t pid = fork();
    if (pid == 0) {
        /* Filho: atende o pedido e termina */
        close(listen_fd);
        close(fd);
        set_socket_timeouts(conn, TCP_TIMEOUT_SEC);
        serve_get(conn);
        close(conn);
        _exit(0);
    }
    if (pid < 0) {
        /* Sem fork: atende no próprio processo */
        set_socket_timeouts(conn, TCP_TIMEOUT_SEC);
        serve_get(conn);
    }
    close(conn);
}

/* ===================== Cliente TCP de peers ===================== */

long long download_from_peer(const char *ip, const char *port, const char *filename) {
    int sock = tcp_connect(ip, port);
    if (sock == -1) {
        printf("Could not connect to peer %s:%s\n", ip, port);
        return -1;
    }

    char req[64];
    int rlen = snprintf(req, sizeof(req), "GET %s\n", filename);
    if (debug) printf("Sending TCP: %s", req);
    if (write_all(sock, req, (size_t)rlen) == -1) { close(sock); return -1; }

    char code[8], st[8], sizebuf[16], delim;

    if (read_token(sock, code, sizeof(code), &delim) < 0) {
        printf("No valid reply from peer\n");
        close(sock); return -1;
    }
    if (strcmp(code, "RGT") != 0 || delim != ' ') {
        printf("Unexpected reply from peer\n");
        close(sock); return -1;
    }
    if (read_token(sock, st, sizeof(st), &delim) < 0) {
        printf("No valid reply from peer\n");
        close(sock); return -1;
    }
    if (strcmp(st, "NOK") == 0) { close(sock); return -2; }
    if (strcmp(st, "OK") != 0 || delim != ' ') {
        printf("Peer replied with an error (%s)\n", st);
        close(sock); return -1;
    }

    /* Fsize: até 8 dígitos */
    int slen = read_token(sock, sizebuf, sizeof(sizebuf), &delim);
    if (slen < 1 || slen > 8 || delim != ' ') {
        printf("Invalid file size received from peer\n");
        close(sock); return -1;
    }
    for (int i = 0; i < slen; i++) {
        if (!isdigit((unsigned char)sizebuf[i])) {
            printf("Invalid file size received from peer\n");
            close(sock); return -1;
        }
    }
    long long fsize = atoll(sizebuf);
    if (fsize > MAX_FSIZE) {
        printf("File size received from peer exceeds 10MB\n");
        close(sock); return -1;
    }

    /* Escreve para um ficheiro temporário; só substitui o destino se tudo correr bem */
    char tmpname[MAX_FILENAME_LEN + 16];
    snprintf(tmpname, sizeof(tmpname), ".%s.part", filename);
    FILE *fp = fopen(tmpname, "wb");
    if (fp == NULL) {
        perror("fopen");
        close(sock); return -1;
    }

    char chunk[8192];
    long long received = 0;
    while (received < fsize) {
        size_t want = sizeof(chunk);
        if ((long long)want > fsize - received) want = (size_t)(fsize - received);
        ssize_t r = read(sock, chunk, want);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) break;
        if (fwrite(chunk, 1, (size_t)r, fp) != (size_t)r) break;
        received += r;
    }
    fclose(fp);

    if (received != fsize) {
        printf("Transfer interrupted (%lld of %lld bytes received)\n", received, fsize);
        remove(tmpname);
        close(sock); return -1;
    }

    /* A mensagem termina em '\n' */
    char end;
    if (read_all(sock, &end, 1) == -1 || end != '\n') {
        if (debug) printf("Warning: reply from peer did not end with '\\n'\n");
    }
    close(sock);   /* o lado que pede fecha a ligação */

    if (rename(tmpname, filename) == -1) {
        perror("rename");
        remove(tmpname);
        return -1;
    }
    return fsize;
}
