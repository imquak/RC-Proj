#ifndef COMMANDS_H
#define COMMANDS_H

/* Comandos UDP (DS) */
void handle_login(int num_args, const char *arg1, const char *arg2);
void handle_unregister(int num_args);
void handle_logout(int num_args);
void handle_publish(int num_args, const char *filename, const char *label);
void handle_remove(int num_args, const char *filename);
void handle_list(int num_args);
void handle_where(int num_args, const char *filename, const char *uid);

/* Comando TCP (DS) */
void handle_versions(int num_args, const char *filename);

/* Comando TCP (peer) */
void handle_get(int num_args, const char *filename);

#endif
