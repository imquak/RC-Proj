#include "common.h"
#include "net.h"
#include "peer.h"
#include "validators.h"

int setup_peer_server(const char *port) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        perror("socket");
        return -1;
    }

    /* permite reutilizar logo o mesmo porto após fechar o programa */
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

static void serve_get(int conn) {
    char cmd[8];
    char filename[MAX_FILENAME_LEN + 2];
    char delim;

    if (read_token(conn, cmd, sizeof(cmd), &delim) < 0) {
        write_all(conn, "ERR\n", 4);
        return;
    }
    if (strcmp(cmd, "GET") != 0 || delim != ' ') {
        write_all(conn, "ERR\n", 4);
        return;
    }

    if (read_token(conn, filename, sizeof(filename), &delim) < 0) {
        write_all(conn, "RGT ERR\n", 8);
        return;
    }
    if (delim != '\n' || !is_valid_filename(filename)) {
        write_all(conn, "RGT ERR\n", 8);
        return;
    }

    if (debug) {
        printf("[peer] GET %s\n", filename);
    }

    long long fsize = get_file_size(filename);
    if (fsize < 0 || fsize > MAX_FSIZE) {
        write_all(conn, "RGT NOK\n", 8);
        return;
    }

    FILE *fp = fopen(filename, "rb");
    if (fp == NULL) {
        write_all(conn, "RGT NOK\n", 8);
        return;
    }

    char header[32];
    int hlen = snprintf(header, sizeof(header), "RGT OK %lld ", fsize);
    if (write_all(conn, header, (size_t)hlen) == -1) {
        fclose(fp);
        return;
    }

    char chunk[8192];
    long long sent = 0;
    while (sent < fsize) {
        size_t to_read = sizeof(chunk);
        if ((long long)to_read > fsize - sent) {
            to_read = (size_t)(fsize - sent);
        }
        size_t r = fread(chunk, 1, to_read, fp);
        if (r == 0) {
            break;
        }
        if (write_all(conn, chunk, r) == -1) {
            fclose(fp);
            return;
        }
        sent += (long long)r;
    }

    fclose(fp);
    if (sent == fsize) {
        write_all(conn, "\n", 1);
    }
}

void accept_peer_connection(void) {
    struct sockaddr_in peer;
    socklen_t plen = sizeof(peer);

    int conn = accept(listen_fd, (struct sockaddr *)&peer, &plen);
    if (conn == -1) {
        if (errno != EINTR) {
            perror("accept");
        }
        return;
    }

    if (debug) {
        printf("[peer] Connection from %s:%d\n", inet_ntoa(peer.sin_addr), ntohs(peer.sin_port));
    }

    pid_t pid = fork();
    if (pid < 0) {
        set_socket_timeouts(conn, TCP_TIMEOUT_SEC);
        serve_get(conn);
        close(conn);
        return;
    }
    if (pid == 0) {
        /* atende num processo filho para não bloquear o terminal */
        close(listen_fd);
        close(fd);
        set_socket_timeouts(conn, TCP_TIMEOUT_SEC);
        serve_get(conn);
        close(conn);
        _exit(0);
    }

    close(conn);
}

static long long read_rgt_header(int sock) {
    char code[8];
    char st[8];
    char sizebuf[16];
    char delim;

    if (read_token(sock, code, sizeof(code), &delim) < 0) {
        printf("No valid reply from peer\n");
        return PEER_DOWNLOAD_ERR;
    }
    if (strcmp(code, "RGT") != 0 || delim != ' ') {
        printf("Unexpected reply from peer\n");
        return PEER_DOWNLOAD_ERR;
    }

    if (read_token(sock, st, sizeof(st), &delim) < 0) {
        printf("No valid reply from peer\n");
        return PEER_DOWNLOAD_ERR;
    }
    if (strcmp(st, "NOK") == 0) {
        return PEER_DOWNLOAD_NOK;
    }
    if (strcmp(st, "OK") != 0 || delim != ' ') {
        printf("Peer replied with an error (%s)\n", st);
        return PEER_DOWNLOAD_ERR;
    }

    int slen = read_token(sock, sizebuf, sizeof(sizebuf), &delim);
    if (slen < 1 || slen > 8 || delim != ' ') {
        printf("Invalid file size received from peer\n");
        return PEER_DOWNLOAD_ERR;
    }
    for (int i = 0; i < slen; i++) {
        if (!isdigit((unsigned char)sizebuf[i])) {
            printf("Invalid file size received from peer\n");
            return PEER_DOWNLOAD_ERR;
        }
    }

    long long fsize = atoll(sizebuf);
    if (fsize > MAX_FSIZE) {
        printf("File size received from peer exceeds 10MB\n");
        return PEER_DOWNLOAD_ERR;
    }

    return fsize;
}

long long download_from_peer(const char *ip, const char *port, const char *filename) {
    int sock = tcp_connect(ip, port);
    if (sock == -1) {
        printf("Could not connect to peer %s:%s\n", ip, port);
        return PEER_DOWNLOAD_ERR;
    }

    char req[64];
    int rlen = snprintf(req, sizeof(req), "GET %s\n", filename);
    if (debug) {
        printf("Sending TCP: %s", req);
    }
    if (write_all(sock, req, (size_t)rlen) == -1) {
        close(sock);
        return PEER_DOWNLOAD_ERR;
    }

    long long fsize = read_rgt_header(sock);
    if (fsize < 0) {
        close(sock);
        return fsize;
    }

    /* grava primeiro num temporário para não deixar o ficheiro estragado se falhar a meio */
    char tmpname[MAX_FILENAME_LEN + 16];
    snprintf(tmpname, sizeof(tmpname), ".%s.part", filename);
    FILE *fp = fopen(tmpname, "wb");
    if (fp == NULL) {
        perror("fopen");
        close(sock);
        return PEER_DOWNLOAD_ERR;
    }

    char chunk[8192];
    long long received = 0;
    while (received < fsize) {
        size_t want = sizeof(chunk);
        if ((long long)want > fsize - received) {
            want = (size_t)(fsize - received);
        }
        ssize_t r = read(sock, chunk, want);
        if (r < 0) {
            if (errno == EINTR) {
                continue;
            }
            break;
        }
        if (r == 0) {
            break;
        }
        if (fwrite(chunk, 1, (size_t)r, fp) != (size_t)r) {
            break;
        }
        received += r;
    }
    fclose(fp);

    if (received != fsize) {
        printf("Transfer interrupted (%lld of %lld bytes received)\n", received, fsize);
        remove(tmpname);
        close(sock);
        return PEER_DOWNLOAD_ERR;
    }

    char end;
    if (read_all(sock, &end, 1) == -1 || end != '\n') {
        if (debug) {
            printf("Warning: reply from peer did not end with '\\n'\n");
        }
    }
    /* quem pede é que fecha a ligação */
    close(sock);

    if (rename(tmpname, filename) == -1) {
        perror("rename");
        remove(tmpname);
        return PEER_DOWNLOAD_ERR;
    }

    return fsize;
}
