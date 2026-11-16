#ifndef COMMON_H
#define COMMON_H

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

extern int fd, errcode;
extern ssize_t n;
extern socklen_t addrlen;
extern struct addrinfo hints, *res;
extern struct sockaddr_in addr;
extern char buffer[4096];

extern int debug;

extern char peerport[6];
extern char dsip[16];
extern char dsport[6];
extern char UID[7];
extern char password[9];
extern char msg[128];
extern char status[8];

#endif