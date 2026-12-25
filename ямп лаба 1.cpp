#include <iostream>
#include <fstream>
#include "Token.h"
#include "HashTable.h"
#include "Lexer.h"
#include "ParseTree.h"
#include "Parser.h"
#include "SemanticAnalyzer.h"

int main() {
    std::ifstream input("input.txt");
    if (!input.is_open()) {
        std::cerr << "Can't open input.txt\n";
        return 1;
    }

    std::ofstream output("output.txt");
    if (!output.is_open()) {
        std::cerr << "can't open output.txt\n";
        input.close();
        return 1;
    }

    HashTable hashTable(101);
    TokenList tokens(128);

    output << "=== ЛЕКСИЧЕСКИЙ АНАЛИЗ ===\n";
    Lexer lexer(input);
    lexer.tokenizeAll(tokens, hashTable, output);
    output << "==========================\n\n";

    output << "=== ПОСЛЕДОВАТЕЛЬНОСТЬ ТОКЕНОВ ===\n";
    for (int i = 0; i < tokens.size(); ++i) {
        const Token& t = tokens.at(i);
        output << i << ": [" << tokenTypeName(t.type) << "] '" << t.lexeme
            << "' (строка " << t.line << ", позиция " << t.column << ")\n";
    }
    output << "==================================\n\n";

    hashTable.print(output);

    ParseTree tree;
    Parser parser(tokens, output);
    parser.parse(tree);

    tree.print(output);

    SemanticAnalyzer semantic(output);
    semantic.analyze(tree);

    input.close();
    output.close();

    std::cout << "Analysis complete. Result in output.txt\n";
    return 0;
}