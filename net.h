#ifndef NET_H
#define NET_H

#include <stddef.h>
#include <sys/types.h>

int udp_request(const char *request, char *reply, size_t reply_size);
int tcp_connect(const char *host, const char *port);
void set_socket_timeouts(int sock, int seconds);
int write_all(int sock, const void *data, size_t len);
int read_all(int sock, void *data, size_t len);
int read_token(int sock, char *buf, size_t size, char *delim);
ssize_t read_line(int sock, char *buf, size_t size);

#endif
