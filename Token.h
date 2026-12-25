#ifndef TOKEN_H
#define TOKEN_H

#include "MyString.h"

enum TokenType {
    TOKEN_KEYWORD,
    TOKEN_IDENTIFIER,
    TOKEN_CONSTANT,
    TOKEN_OPERATOR,
    TOKEN_DELIMITER,
    TOKEN_ERROR,
    TOKEN_EOF
};

struct Token {
    TokenType type;
    MyString lexeme;
    int line;
    int column;
};

class TokenList {
private:
    Token* items;
    int count;
    int capacity;

    void grow() {
        int newCap = capacity * 2;
        Token* next = new Token[newCap];
        for (int i = 0; i < count; ++i) {
            next[i] = items[i];
        }
        delete[] items;
        items = next;
        capacity = newCap;
    }

public:
    TokenList(int initCap = 64) : items(new Token[initCap]), count(0), capacity(initCap) {}

    ~TokenList() {
        delete[] items;
    }

    void push(const Token& tok) {
        if (count >= capacity) {
            grow();
        }
        items[count++] = tok;
    }

    int size() const {
        return count;
    }

    const Token& at(int index) const {
        return items[index];
    }
};

inline const char* tokenTypeName(TokenType type) {
    switch (type) {
    case TOKEN_KEYWORD:    return "Keyword";
    case TOKEN_IDENTIFIER: return "Identifier";
    case TOKEN_CONSTANT:   return "Constant";
    case TOKEN_OPERATOR:   return "Operator";
    case TOKEN_DELIMITER:  return "Delimiter";
    case TOKEN_ERROR:      return "Error";
    case TOKEN_EOF:        return "EOF";
    default:               return "Unknown";
    }
}

#endif