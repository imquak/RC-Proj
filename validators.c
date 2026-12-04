#include "validators.h"
#include "common.h"

int is_loggedin(void) {
    return strlen(UID) == 6 && strlen(password) == 8;
}

int is_valid_uid(const char *uid) {
    if (uid == NULL || strlen(uid) != 6) {
        return 0;
    }
    for (int i = 0; i < 6; i++) {
        if (!isdigit((unsigned char)uid[i])) {
            return 0;
        }
    }
    return 1;
}

int is_valid_password(const char *pwd) {
    if (pwd == NULL || strlen(pwd) != 8) {
        return 0;
    }
    for (int i = 0; i < 8; i++) {
        if (!isalnum((unsigned char)pwd[i])) {
            return 0;
        }
    }
    return 1;
}

int is_valid_ip(const char *ip) {
    if (ip == NULL) {
        return 0;
    }

    int num = 0;
    int dots = 0;
    int digits = 0;

    while (*ip != '\0') {
        if (*ip == '.') {
            dots++;
            if (digits == 0 || dots > 3) {
                return 0;
            }
            digits = 0;
            num = 0;
        } else if (isdigit((unsigned char)*ip)) {
            /* evita zeros à esquerda tipo 01 */
            if (digits == 1 && num == 0) {
                return 0;
            }
            num = num * 10 + (*ip - '0');
            if (num > 255) {
                return 0;
            }
            digits++;
        } else {
            return 0;
        }
        ip++;
    }

    if (digits == 0 || dots != 3) {
        return 0;
    }
    return 1;
}

int is_valid_port(const char *port) {
    if (port == NULL) {
        return 0;
    }

    int len = (int)strlen(port);
    if (len < 1 || len > 5) {
        return 0;
    }
    for (int i = 0; i < len; i++) {
        if (!isdigit((unsigned char)port[i])) {
            return 0;
        }
    }

    int p = atoi(port);
    return p > 0 && p < 65536;
}

int is_valid_filename(const char *filename) {
    if (filename == NULL) {
        return 0;
    }

    int len = (int)strlen(filename);
    if (len < 5 || len > MAX_FILENAME_LEN) {
        return 0;
    }

    const char *dot = strrchr(filename, '.');
    if (dot == NULL || strlen(dot) != 4) {
        return 0;
    }

    int base_len = (int)(dot - filename);
    if (base_len < 1 || base_len > 20) {
        return 0;
    }

    for (int i = 0; i < base_len; i++) {
        unsigned char c = (unsigned char)filename[i];
        if (!isalnum(c) && filename[i] != '-' && filename[i] != '_') {
            return 0;
        }
    }
    for (int i = 1; i <= 3; i++) {
        if (!isalnum((unsigned char)dot[i])) {
            return 0;
        }
    }
    return 1;
}

int is_valid_label(const char *label) {
    if (label == NULL) {
        return 0;
    }

    int len = (int)strlen(label);
    if (len < 1 || len > MAX_LABEL_LEN) {
        return 0;
    }
    for (int i = 0; i < len; i++) {
        unsigned char c = (unsigned char)label[i];
        if (!isalnum(c) && label[i] != '-' && label[i] != '_') {
            return 0;
        }
    }
    return 1;
}

long long get_file_size(const char *filename) {
    struct stat st;
    if (stat(filename, &st) != 0) {
        return -1;
    }
    /* garante que é um ficheiro normal e não uma pasta */
    if (!S_ISREG(st.st_mode)) {
        return -1;
    }
    return (long long)st.st_size;
}
