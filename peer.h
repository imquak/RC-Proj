#ifndef PEER_H
#define PEER_H

#define PEER_DOWNLOAD_ERR -1
#define PEER_DOWNLOAD_NOK -2

int setup_peer_server(const char *port);
void accept_peer_connection(void);
long long download_from_peer(const char *ip, const char *port, const char *filename);

#endif
