/*
 * File: scanner.c
 * Author: Jonathan Silvestri
 * Purpose: Generates a token upon request and returns the lexeme
 *          and a token for the parser
 */

#include <stdio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "scanner.h"

int line_number = 1;
char *lexeme = NULL;

char *cmm_strdup(const char *s) {
    size_t len;
    char *copy;
    if (s == NULL) {
        return NULL;
    }
    len = strlen(s) + 1;
    copy = (char *)malloc(len);
    if (copy == NULL) {
        fprintf(stderr, "ERROR: Out of memory\n");
        exit(1);
    }
    memcpy(copy, s, len);
    return copy;
}

static void set_lexeme(const char *buf) {
    free(lexeme);
    lexeme = cmm_strdup(buf);
}

static void buf_push(char **buf, size_t *cap, size_t *len, char ch) {
    if (*len + 2 > *cap) {
        size_t new_cap = (*cap) * 2;
        char *new_buf = (char *)realloc(*buf, new_cap);
        if (new_buf == NULL) {
            fprintf(stderr, "ERROR: Out of memory\n");
            exit(1);
        }
        *buf = new_buf;
        *cap = new_cap;
    }
    (*buf)[(*len)++] = ch;
    (*buf)[*len] = '\0';
}

int get_token(void) {
    int c;
    size_t cap;
    size_t len;
    char *buffer;

    for (;;) {
        c = getchar();

        /* skip whitespace and newlines (including \r for CRLF files) */
        while (c != EOF && isspace((unsigned char)c)) {
            if (c == '\n') {
                line_number++;
            }
            c = getchar();
        }

        if (c == EOF) {
            return EOF;
        }

        /* handle '/' or block comments */
        if (c == '/') {
            int next = getchar();
            if (next != '*') {
                if (next != EOF) {
                    ungetc(next, stdin);
                }
                set_lexeme("/");
                return opDIV;
            }
            /* inside block comment */
            for (;;) {
                c = getchar();
                if (c == '\n') {
                    line_number++;
                }
                if (c == '*') {
                    next = getchar();
                    if (next == '/') {
                        break;
                    }
                    if (next != EOF) {
                        ungetc(next, stdin);
                    }
                }
                if (c == EOF) {
                    set_lexeme("/*");
                    return UNDEF;
                }
            }
            continue;
        }

        break;
    }

    cap = 128;
    len = 0;
    buffer = (char *)malloc(cap);
    if (buffer == NULL) {
        fprintf(stderr, "ERROR: Out of memory\n");
        exit(1);
    }
    buffer[0] = '\0';
    buf_push(&buffer, &cap, &len, (char)c);

    if (isalpha((unsigned char)c)) {
        while ((c = getchar()) != EOF) {
            if (!isalnum((unsigned char)c) && c != '_') {
                ungetc(c, stdin);
                break;
            }
            buf_push(&buffer, &cap, &len, (char)c);
        }
        set_lexeme(buffer);
        free(buffer);

        if (strcmp(lexeme, "int") == 0) {
            return kwINT;
        }
        if (strcmp(lexeme, "if") == 0) {
            return kwIF;
        }
        if (strcmp(lexeme, "else") == 0) {
            return kwELSE;
        }
        if (strcmp(lexeme, "while") == 0) {
            return kwWHILE;
        }
        if (strcmp(lexeme, "return") == 0) {
            return kwRETURN;
        }
        return ID;
    } else if (isdigit((unsigned char)c)) {
        while ((c = getchar()) != EOF) {
            if (!isdigit((unsigned char)c)) {
                ungetc(c, stdin);
                break;
            }
            buf_push(&buffer, &cap, &len, (char)c);
        }
        set_lexeme(buffer);
        free(buffer);
        return INTCON;
    } else if (c == '(') {
        set_lexeme(buffer);
        free(buffer);
        return LPAREN;
    } else if (c == ')') {
        set_lexeme(buffer);
        free(buffer);
        return RPAREN;
    } else if (c == '{') {
        set_lexeme(buffer);
        free(buffer);
        return LBRACE;
    } else if (c == '}') {
        set_lexeme(buffer);
        free(buffer);
        return RBRACE;
    } else if (c == ',') {
        set_lexeme(buffer);
        free(buffer);
        return COMMA;
    } else if (c == ';') {
        set_lexeme(buffer);
        free(buffer);
        return SEMI;
    } else if (c == '=') {
        int next = getchar();
        if (next == '=') {
            buf_push(&buffer, &cap, &len, (char)next);
            set_lexeme(buffer);
            free(buffer);
            return opEQ;
        }
        if (next != EOF) {
            ungetc(next, stdin);
        }
        set_lexeme(buffer);
        free(buffer);
        return opASSG;
    } else if (c == '+') {
        set_lexeme(buffer);
        free(buffer);
        return opADD;
    } else if (c == '-') {
        set_lexeme(buffer);
        free(buffer);
        return opSUB;
    } else if (c == '*') {
        set_lexeme(buffer);
        free(buffer);
        return opMUL;
    } else if (c == '!') {
        int next = getchar();
        if (next == '=') {
            buf_push(&buffer, &cap, &len, (char)next);
            set_lexeme(buffer);
            free(buffer);
            return opNE;
        }
        if (next != EOF) {
            ungetc(next, stdin);
        }
        set_lexeme(buffer);
        free(buffer);
        return UNDEF;
    } else if (c == '>') {
        int next = getchar();
        if (next == '=') {
            buf_push(&buffer, &cap, &len, (char)next);
            set_lexeme(buffer);
            free(buffer);
            return opGE;
        }
        if (next != EOF) {
            ungetc(next, stdin);
        }
        set_lexeme(buffer);
        free(buffer);
        return opGT;
    } else if (c == '<') {
        int next = getchar();
        if (next == '=') {
            buf_push(&buffer, &cap, &len, (char)next);
            set_lexeme(buffer);
            free(buffer);
            return opLE;
        }
        if (next != EOF) {
            ungetc(next, stdin);
        }
        set_lexeme(buffer);
        free(buffer);
        return opLT;
    } else if (c == '&') {
        int next = getchar();
        if (next == '&') {
            buf_push(&buffer, &cap, &len, (char)next);
            set_lexeme(buffer);
            free(buffer);
            return opAND;
        }
        if (next != EOF) {
            ungetc(next, stdin);
        }
        set_lexeme(buffer);
        free(buffer);
        return UNDEF;
    } else if (c == '|') {
        int next = getchar();
        if (next == '|') {
            buf_push(&buffer, &cap, &len, (char)next);
            set_lexeme(buffer);
            free(buffer);
            return opOR;
        }
        if (next != EOF) {
            ungetc(next, stdin);
        }
        set_lexeme(buffer);
        free(buffer);
        return UNDEF;
    } else {
        set_lexeme(buffer);
        free(buffer);
        return UNDEF;
    }
}
