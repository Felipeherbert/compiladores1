#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "lexer.h"

typedef struct {
    const char *source;
    int pos;
    int line;
    int column;
} Lexer;

void init_token_list(TokenList *list) {
    list->size = 0;
    list->capacity = 10;
    list->data = malloc(sizeof(Token) * list->capacity);
}

void add_token(TokenList *list, Token token) {
    if (list->size >= list->capacity) {
        list->capacity *= 2;
        list->data = realloc(list->data, sizeof(Token) * list->capacity);
    }
    list->data[list->size++] = token;
}

void free_token_list(TokenList *list) {
    for (int i = 0; i < list->size; i++) {
        free(list->data[i].type);
        free(list->data[i].value);
    }
    free(list->data);
    list->data = NULL;
    list->size = 0;
    list->capacity = 0;
}

Token create_token(const char *type, const char *value, int line, int column) {
    Token token;
    token.type = strdup(type);
    token.value = strdup(value);
    token.line = line;
    token.column = column;
    return token;
}

void print_token(Token token) {
    printf("(\"%s\", \"%s\", %d, %d)\n", token.type, token.value, token.line, token.column);
}

char peek(Lexer *lexer) {
    return lexer->source[lexer->pos];
}

char peek_next(Lexer *lexer) {
    if (lexer->source[lexer->pos] == '\0') return '\0';
    return lexer->source[lexer->pos + 1];
}

char advance(Lexer *lexer) {
    char c = lexer->source[lexer->pos++];
    if (c == '\n') {
        lexer->line++;
        lexer->column = 1;
    } else {
        lexer->column++;
    }
    return c;
}

void skip_ignorables(Lexer *lexer) {
    while (1) {
        char c = peek(lexer);
        if (isspace((unsigned char)c)) {
            advance(lexer);
        } else if (c == '/' && peek_next(lexer) == '/') {
            // Line comment
            while (peek(lexer) != '\n' && peek(lexer) != '\0') {
                advance(lexer);
            }
        } else if (c == '/' && peek_next(lexer) == '*') {
            // Block comment
            int start_line = lexer->line;
            int start_col = lexer->column;
            advance(lexer); // /
            advance(lexer); // *
            while (!(peek(lexer) == '*' && peek_next(lexer) == '/') && peek(lexer) != '\0') {
                advance(lexer);
            }
            if (peek(lexer) == '\0') {
                fprintf(stderr, "Lexical Error: Unterminated block comment at line %d, column %d\n", start_line, start_col);
                exit(1);
            }
            advance(lexer); // *
            advance(lexer); // /
        } else {
            break;
        }
    }
}

int is_keyword(const char *word) {
    const char *keywords[] = {
        "if", "else", "while", "for", "return", "int", "float", "void", "true", "false"
    };
    int num_keywords = sizeof(keywords) / sizeof(keywords[0]);
    for (int i = 0; i < num_keywords; i++) {
        if (strcmp(word, keywords[i]) == 0) return 1;
    }
    return 0;
}

Token read_word(Lexer *lexer) {
    int start_line = lexer->line;
    int start_col = lexer->column;
    char buffer[256];
    int i = 0;
    while (isalnum((unsigned char)peek(lexer)) || peek(lexer) == '_') {
        if (i < 255) {
            buffer[i++] = advance(lexer);
        } else {
            fprintf(stderr, "Lexical Error: Identifier too long at line %d, column %d\n", start_line, start_col);
            exit(1);
        }
    }
    buffer[i] = '\0';
    if (is_keyword(buffer)) {
        return create_token("KEYWORD", buffer, start_line, start_col);
    }
    return create_token("IDENTIFIER", buffer, start_line, start_col);
}

Token read_number(Lexer *lexer) {
    int start_line = lexer->line;
    int start_col = lexer->column;
    char buffer[256];
    int i = 0;
    int is_float = 0;

    while (isdigit((unsigned char)peek(lexer))) {
        if (i < 255) buffer[i++] = advance(lexer);
        else { fprintf(stderr, "Lexical Error: Number too long at line %d, column %d\n", start_line, start_col); exit(1); }
    }

    if (peek(lexer) == '.') {
        is_float = 1;
        if (i < 255) buffer[i++] = advance(lexer);
        else { fprintf(stderr, "Lexical Error: Number too long at line %d, column %d\n", start_line, start_col); exit(1); }
        while (isdigit((unsigned char)peek(lexer))) {
            if (i < 255) buffer[i++] = advance(lexer);
            else { fprintf(stderr, "Lexical Error: Number too long at line %d, column %d\n", start_line, start_col); exit(1); }
        }
    }

    if (peek(lexer) == 'e' || peek(lexer) == 'E') {
        is_float = 1;
        if (i < 255) buffer[i++] = advance(lexer);
        else { fprintf(stderr, "Lexical Error: Number too long at line %d, column %d\n", start_line, start_col); exit(1); }
        if (peek(lexer) == '+' || peek(lexer) == '-') {
            if (i < 255) buffer[i++] = advance(lexer);
            else { fprintf(stderr, "Lexical Error: Number too long at line %d, column %d\n", start_line, start_col); exit(1); }
        }
        while (isdigit((unsigned char)peek(lexer))) {
            if (i < 255) buffer[i++] = advance(lexer);
            else { fprintf(stderr, "Lexical Error: Number too long at line %d, column %d\n", start_line, start_col); exit(1); }
        }
    }

    buffer[i] = '\0';
    return create_token(is_float ? "FLOAT" : "INTEGER", buffer, start_line, start_col);
}

Token read_string(Lexer *lexer) {
    int start_line = lexer->line;
    int start_col = lexer->column;
    advance(lexer); // "
    char buffer[1024];
    int i = 0;
    while (peek(lexer) != '"' && peek(lexer) != '\0') {
        if (peek(lexer) == '\n') {
            fprintf(stderr, "Lexical Error: Unterminated string at line %d, column %d\n", start_line, start_col);
            exit(1);
        }
        if (i >= 1023) {
            fprintf(stderr, "Lexical Error: String too long at line %d, column %d\n", start_line, start_col);
            exit(1);
        }
        if (peek(lexer) == '\\') {
            advance(lexer);
            char c = advance(lexer);
            if (c == '"') buffer[i++] = '"';
            else if (c == '\\') buffer[i++] = '\\';
            else if (c == 'n') buffer[i++] = '\n';
            else if (c == 't') buffer[i++] = '\t';
            else {
                // Keep as is or handle other escapes
                if (i < 1022) {
                    buffer[i++] = '\\';
                    buffer[i++] = c;
                } else {
                    fprintf(stderr, "Lexical Error: String too long at line %d, column %d\n", start_line, start_col);
                    exit(1);
                }
            }
        } else {
            buffer[i++] = advance(lexer);
        }
    }
    if (peek(lexer) == '\0') {
        fprintf(stderr, "Lexical Error: Unterminated string at line %d, column %d\n", start_line, start_col);
        exit(1);
    }
    advance(lexer); // "
    buffer[i] = '\0';
    return create_token("STRING", buffer, start_line, start_col);
}

Token read_operator_or_delimiter(Lexer *lexer) {
    int start_line = lexer->line;
    int start_col = lexer->column;
    char c = advance(lexer);
    char next = peek(lexer);
    char buffer[3] = {c, '\0', '\0'};

    // Double-character operators
    if ((c == '=' && next == '=') ||
        (c == '!' && next == '=') ||
        (c == '<' && next == '=') ||
        (c == '>' && next == '=') ||
        (c == '&' && next == '&') ||
        (c == '|' && next == '|')) {
        buffer[1] = advance(lexer);
        buffer[2] = '\0';
        return create_token("OPERATOR", buffer, start_line, start_col);
    }

    // Single-character operators
    if (strchr("=+-*/<>!&|", c)) {
        return create_token("OPERATOR", buffer, start_line, start_col);
    }

    // Delimiters
    if (strchr(";,(){}[]", c)) {
        return create_token("DELIMITER", buffer, start_line, start_col);
    }

    fprintf(stderr, "Lexical Error: Unexpected character '%c' at line %d, column %d\n", c, start_line, start_col);
    exit(1);
}

TokenList tokenize(const char *source) {
    Lexer lexer = {source, 0, 1, 1};
    TokenList list;
    init_token_list(&list);

    while (1) {
        skip_ignorables(&lexer);
        char c = peek(&lexer);

        if (c == '\0') {
            add_token(&list, create_token("EOF", "", lexer.line, lexer.column));
            break;
        }

        if (isalpha((unsigned char)c) || c == '_') {
            add_token(&list, read_word(&lexer));
        } else if (isdigit((unsigned char)c)) {
            add_token(&list, read_number(&lexer));
        } else if (c == '"') {
            add_token(&list, read_string(&lexer));
        } else {
            add_token(&list, read_operator_or_delimiter(&lexer));
        }
    }

    return list;
}
