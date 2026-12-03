#ifndef PEER_H
#define PEER_H

/* Cria o socket TCP de escuta no peerport. Devolve o socket ou -1. */
int setup_peer_server(const char *port);

/* Aceita uma ligação pendente em listen_fd e atende o pedido GET
 * num processo filho (para não bloquear a interface do utilizador). */
void accept_peer_connection(void);

/* Descarrega filename do peer ip:port. Guarda em ./filename.
 * Devolve o tamanho recebido, -2 se o peer respondeu NOK, -1 noutros erros. */
long long download_from_peer(const char *ip, const char *port, const char *filename);

#endif
