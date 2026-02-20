#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include "lexer.h"

void test_keywords_identifiers() {
    printf("Testing keywords and identifiers...\n");
    const char *source = "if else while for return int float void true false identifier _ident123";
    TokenList tokens = tokenize(source);

    const char *expected_types[] = {
        "KEYWORD", "KEYWORD", "KEYWORD", "KEYWORD", "KEYWORD", "KEYWORD", "KEYWORD", "KEYWORD", "KEYWORD", "KEYWORD",
        "IDENTIFIER", "IDENTIFIER", "EOF"
    };
    const char *expected_values[] = {
        "if", "else", "while", "for", "return", "int", "float", "void", "true", "false",
        "identifier", "_ident123", ""
    };

    assert(tokens.size == 13);
    for (int i = 0; i < tokens.size; i++) {
        assert(strcmp(tokens.data[i].type, expected_types[i]) == 0);
        assert(strcmp(tokens.data[i].value, expected_values[i]) == 0);
    }

    free_token_list(&tokens);
    printf("Passed!\n");
}

void test_numbers() {
    printf("Testing numbers...\n");
    // My code for read_number: if (peek(lexer) == '.') { is_float = 1; ... }
    // But tokenize calls read_number only if isdigit(c). So .5 will be handled by read_operator_or_delimiter and fail.
    // Let me check PRD for .5. "Digits followed by . and digits". So maybe it must start with a digit.

    TokenList tokens = tokenize("42 3.14 2.5e10 1.2E-3 0 0.5");

    assert(tokens.size == 7); // 6 numbers + EOF

    assert(strcmp(tokens.data[0].type, "INTEGER") == 0);
    assert(strcmp(tokens.data[0].value, "42") == 0);

    assert(strcmp(tokens.data[1].type, "FLOAT") == 0);
    assert(strcmp(tokens.data[1].value, "3.14") == 0);

    assert(strcmp(tokens.data[2].type, "FLOAT") == 0);
    assert(strcmp(tokens.data[2].value, "2.5e10") == 0);

    assert(strcmp(tokens.data[3].type, "FLOAT") == 0);
    assert(strcmp(tokens.data[3].value, "1.2E-3") == 0);

    assert(strcmp(tokens.data[4].type, "INTEGER") == 0);
    assert(strcmp(tokens.data[4].value, "0") == 0);

    assert(strcmp(tokens.data[5].type, "FLOAT") == 0);
    assert(strcmp(tokens.data[5].value, "0.5") == 0);

    free_token_list(&tokens);
    printf("Passed!\n");
}

void test_strings() {
    printf("Testing strings...\n");
    const char *source = "\"hello\" \"world\\n\" \"quote: \\\"\" \"backslash: \\\\\"";
    TokenList tokens = tokenize(source);

    assert(tokens.size == 5);

    assert(strcmp(tokens.data[0].value, "hello") == 0);
    assert(strcmp(tokens.data[1].value, "world\n") == 0);
    assert(strcmp(tokens.data[2].value, "quote: \"") == 0);
    assert(strcmp(tokens.data[3].value, "backslash: \\") == 0);

    free_token_list(&tokens);
    printf("Passed!\n");
}

void test_operators_delimiters() {
    printf("Testing operators and delimiters...\n");
    const char *source = "= + - * / < > ! & | == != <= >= && || ; , ( ) { } [ ]";
    TokenList tokens = tokenize(source);

    // 10 single-char ops, 6 double-char ops, 8 delimiters = 24 tokens + EOF
    assert(tokens.size == 25);

    for (int i = 0; i < 16; i++) {
        assert(strcmp(tokens.data[i].type, "OPERATOR") == 0);
    }
    for (int i = 16; i < 24; i++) {
        assert(strcmp(tokens.data[i].type, "DELIMITER") == 0);
    }

    assert(strcmp(tokens.data[10].value, "==") == 0);
    assert(strcmp(tokens.data[15].value, "||") == 0);
    assert(strcmp(tokens.data[16].value, ";") == 0);

    free_token_list(&tokens);
    printf("Passed!\n");
}

void test_comments() {
    printf("Testing comments...\n");
    const char *source = "// line comment\n"
                         "int x; /* block\n"
                         "comment */ float y;";
    TokenList tokens = tokenize(source);

    assert(tokens.size == 7); // int, x, ;, float, y, ;, EOF
    assert(strcmp(tokens.data[0].value, "int") == 0);
    assert(strcmp(tokens.data[3].value, "float") == 0);

    free_token_list(&tokens);
    printf("Passed!\n");
}

int main() {
    test_keywords_identifiers();
    test_numbers();
    test_strings();
    test_operators_delimiters();
    test_comments();
    printf("All tests passed!\n");
    return 0;
}
