#include "validators.h"
#include "common.h"

int is_loggedin(void) { 
    return strlen(UID) == 6 && strlen(password) == 8; 
} 

int is_valid_uid(const char *uid) { 
    if (strlen(uid) != 6) return 0; 
    for (int i = 0; i < 6; i++) { 
        if (!isdigit((unsigned char)uid[i])) return 0; 
    } 
    return 1; 
} 

int is_valid_password(const char *password) { 
    if (strlen(password) != 8) return 0; 
    for (int i = 0; i < 8; i++) { 
        if (!isalnum((unsigned char)password[i])) return 0; 
    } 
    return 1; 
} 

int is_valid_ip(const char *ip) { 
    if (ip == NULL) return 0; 
    int num = 0, dots = 0, chars = 0; 
    while (*ip != '\0') { 
        if (*ip == '.') { 
            dots++; 
            if (chars == 0 || dots > 3) return 0;  
            chars = 0; num = 0; 
        } else if (isdigit((unsigned char)*ip)) { 
            if (chars == 1 && num == 0) return 0;  
            num = num * 10 + (*ip - '0'); 
            if (num > 255) return 0;  
            chars++; 
        } else { 
            return 0;  
        } 
        ip++; 
    } 
    if (chars == 0 || dots != 3) return 0; 
    return 1; 
} 

/* Porta: inteiro decimal entre 1 e 65535 (só dígitos) */
int is_valid_port(const char *port) {
    if (port == NULL) return 0;
    int len = strlen(port);
    if (len < 1 || len > 5) return 0;
    for (int i = 0; i < len; i++) {
        if (!isdigit((unsigned char)port[i])) return 0;
    }
    int p = atoi(port);
    return p > 0 && p < 65536;
}

int is_valid_filename(const char *filename) {
    if (filename == NULL) return 0;
    int len = strlen(filename);
    if (len < 5 || len > 24) return 0;
    
    const char *dot = strrchr(filename, '.');
    if (dot == NULL) return 0;
    if (strlen(dot) != 4) return 0;
    
    int base_len = dot - filename;
    if (base_len < 1 || base_len > 20) return 0;
    
    for (int i = 0; i < base_len; i++) {
        if (!isalnum((unsigned char)filename[i]) && filename[i] != '-' && filename[i] != '_') return 0;
    }
    for (int i = 1; i <= 3; i++) {
        if (!isalnum((unsigned char)dot[i])) return 0;
    }
    return 1;
}

int is_valid_label(const char *label) {
    if (label == NULL) return 0;
    int len = strlen(label);
    if (len < 1 || len > 20) return 0;
    for (int i = 0; i < len; i++) {
        /* Label: 1-20 caracteres, letras, dígitos, '-' e '_' (secção 4.4) */
        if (!isalnum((unsigned char)label[i]) && label[i] != '-' && label[i] != '_') return 0;
    }
    return 1;
}

long long get_file_size(const char *filename) {
    struct stat st;
    if (stat(filename, &st) == 0) {
        if (S_ISREG(st.st_mode)) {
            return (long long)st.st_size;
        }
    }
    return -1;
}