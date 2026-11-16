#ifndef VALIDATORS_H
#define VALIDATORS_H

int is_loggedin(void);
int is_valid_uid(const char *uid);
int is_valid_password(const char *password);
int is_valid_ip(const char *ip);
int is_valid_port(const char *port);
int is_valid_filename(const char *filename);
int is_valid_label(const char *label);
long long get_file_size(const char *filename);

#endif