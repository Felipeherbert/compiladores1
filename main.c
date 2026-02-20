#include <stdio.h>
#include "lexer.h"

int main() {
    const char *source = "int main() {\n"
                         "    float x = 3.14;\n"
                         "    if (x >= 2.0) {\n"
                         "        return true;\n"
                         "    }\n"
                         "}";

    TokenList tokens = tokenize(source);

    for (int i = 0; i < tokens.size; i++) {
        print_token(tokens.data[i]);
    }

    free_token_list(&tokens);
    return 0;
}
