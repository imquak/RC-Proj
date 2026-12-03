#include "common.h"
#include "net.h"

int udp_request(const char *request, char *reply, size_t reply_size) {
    struct sockaddr_in from;
    socklen_t fromlen;

    for (int attempt = 0; attempt < UDP_MAX_TRIES; attempt++) {
        if (debug) printf("Sending: %s", request);

        if (sendto(fd, request, strlen(request), 0, res->ai_addr, res->ai_addrlen) == -1) {
            perror("sendto");
            return -1;
        }

        fromlen = sizeof(from);
        ssize_t r = recvfrom(fd, reply, reply_size - 1, 0, (struct sockaddr *)&from, &fromlen);
        if (r >= 0) {
            reply[r] = '\0';
            if (debug) printf("Received: %s", reply);
            return (int)r;
        }
        /* Timeout (EAGAIN) ou sinal: tenta de novo. Outros erros: desiste. */
        if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
            perror("recvfrom");
            return -1;
        }
        if (debug) printf("Timeout, retrying (%d/%d)...\n", attempt + 1, UDP_MAX_TRIES);
    }
    printf("No response from the DS. Please try again later.\n");
    return -1;
}

void set_socket_timeouts(int sock, int seconds) {
    struct timeval tv;
    tv.tv_sec = seconds;
    tv.tv_usec = 0;
    setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
}

int tcp_connect(const char *host, const char *port) {
    struct addrinfo hints, *ai;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(host, port, &hints, &ai) != 0) return -1;

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) { freeaddrinfo(ai); return -1; }

    /* Em Linux o SO_SNDTIMEO também limita o tempo do connect() */
    set_socket_timeouts(sock, TCP_TIMEOUT_SEC);

    if (connect(sock, ai->ai_addr, ai->ai_addrlen) == -1) {
        freeaddrinfo(ai);
        close(sock);
        return -1;
    }
    freeaddrinfo(ai);
    return sock;
}

int write_all(int sock, const void *data, size_t len) {
    const char *p = data;
    while (len > 0) {
        ssize_t w = write(sock, p, len);
        if (w < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (w == 0) return -1;
        p += w;
        len -= (size_t)w;
    }
    return 0;
}

int read_all(int sock, void *data, size_t len) {
    char *p = data;
    while (len > 0) {
        ssize_t r = read(sock, p, len);
        if (r < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (r == 0) return -1;   /* ligação fechada antes do tempo */
        p += r;
        len -= (size_t)r;
    }
    return 0;
}

int read_token(int sock, char *buf, size_t size, char *delim) {
    size_t len = 0;
    while (1) {
        char c;
        ssize_t r = read(sock, &c, 1);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) return -1;
        if (c == ' ' || c == '\n') {
            buf[len] = '\0';
            if (delim) *delim = c;
            return (int)len;
        }
        if (len + 1 >= size) return -1;
        buf[len++] = c;
    }
}

ssize_t read_line(int sock, char *buf, size_t size) {
    size_t total = 0;
    while (total < size - 1) {
        ssize_t r = read(sock, buf + total, size - 1 - total);
        if (r < 0 && errno == EINTR) continue;
        if (r <= 0) break;
        /* Só é preciso procurar '\n' nos bytes acabados de ler */
        int found = memchr(buf + total, '\n', (size_t)r) != NULL;
        total += (size_t)r;
        if (found) break;
    }
    buf[total] = '\0';
    if (memchr(buf, '\n', total) == NULL) return -1;
    return (ssize_t)total;
}
