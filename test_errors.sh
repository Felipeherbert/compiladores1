#!/bin/bash

# Function to run a test case and expect failure
test_error() {
    local input="$1"
    local expected_msg="$2"
    echo "Testing error: $input"
    echo "$input" > temp_input.txt

    # We need a small main program that reads from a file or string
    # Let's just use a one-liner C program
    ./error_test "$input" 2> error_output.txt
    if [ $? -eq 1 ]; then
        if grep -q "$expected_msg" error_output.txt; then
            echo "Passed!"
        else
            echo "Failed: Expected message '$expected_msg', but got:"
            cat error_output.txt
            exit 1
        fi
    else
        echo "Failed: Expected exit code 1, but got $?"
        exit 1
    fi
}

# Compile error_test
cat <<EOF > error_test.c
#include <stdio.h>
#include "lexer.h"
int main(int argc, char **argv) {
    if (argc < 2) return 0;
    TokenList tokens = tokenize(argv[1]);
    free_token_list(&tokens);
    return 0;
}
EOF
gcc -Wall -Wextra -g -o error_test error_test.c lexer.o

test_error "\"unterminated string" "Lexical Error: Unterminated string at line 1, column 1"
test_error "/* unterminated block comment" "Lexical Error: Unterminated block comment at line 1, column 1"
test_error "@" "Lexical Error: Unexpected character '@' at line 1, column 1"

# Test buffer overflow
LONG_IDENT=$(printf 'v%.0s' {1..256})
test_error "$LONG_IDENT" "Lexical Error: Identifier too long at line 1, column 1"

rm error_test.c error_test temp_input.txt error_output.txt
echo "All error tests passed!"
