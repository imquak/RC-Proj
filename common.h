#ifndef COMMON_H
#define COMMON_H

#define _POSIX_C_SOURCE 200112L

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

/* Protocol limits (enunciado, secção 4.4) */
#define MAX_FSIZE        10000000LL   /* 10 MB */
#define MAX_FILENAME_LEN 24
#define MAX_LABEL_LEN    20

/* Timeouts / retransmissões */
#define UDP_TIMEOUT_SEC  3            /* tempo de espera por resposta UDP */
#define UDP_MAX_TRIES    3            /* nº de tentativas UDP antes de desistir */
#define TCP_TIMEOUT_SEC  10           /* timeout de leitura/escrita em TCP */

/* Sockets / endereço do DS (definidos em main.c) */
extern int fd;                        /* socket UDP para o DS */
extern int listen_fd;                 /* socket TCP do servidor de peers */
extern struct addrinfo *res;          /* endereço UDP do DS */

extern int debug;

extern char peerport[6];
extern char dsip[16];
extern char dsport[6];
extern char UID[7];
extern char password[9];

#endif
