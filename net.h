#ifndef NET_H
#define NET_H

#include <stddef.h>
#include <sys/types.h>

/* Envia um pedido UDP ao DS e espera a resposta (com timeout e retransmissão).
 * Devolve o nº de bytes recebidos ou -1 em caso de erro/timeout. */
int udp_request(const char *request, char *reply, size_t reply_size);

/* Abre uma ligação TCP para host:port (com timeouts). Devolve o socket ou -1. */
int tcp_connect(const char *host, const char *port);

/* Aplica timeouts de leitura e escrita a um socket. */
void set_socket_timeouts(int sock, int seconds);

/* Escreve exatamente len bytes (trata escritas parciais). 0 = OK, -1 = erro. */
int write_all(int sock, const void *data, size_t len);

/* Lê exatamente len bytes (trata leituras parciais). 0 = OK, -1 = erro/EOF. */
int read_all(int sock, void *data, size_t len);

/* Lê um token terminado por ' ' ou '\n' (byte a byte).
 * Guarda o delimitador em *delim. Devolve o comprimento ou -1 em erro/overflow. */
int read_token(int sock, char *buf, size_t size, char *delim);

/* Lê do socket até encontrar '\n' (ou o buffer encher / ligação fechar).
 * Devolve o nº de bytes lidos ou -1 se a mensagem não terminar em '\n'. */
ssize_t read_line(int sock, char *buf, size_t size);

#endif
