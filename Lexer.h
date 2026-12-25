#ifndef LEXER_H
#define LEXER_H

#include "Token.h"
#include "HashTable.h"
#include <fstream>
#include <cctype>

class Lexer {
private:
    std::ifstream& input;
    int line;
    int column;
    char currentChar;
    bool eofReached;

    void advanceChar() {
        char ch;
        if (input.get(ch)) {
            currentChar = ch;
            if (currentChar == '\n') {
                line += 1;
                column = 0;
            }
            else {
                column += 1;
            }
        }
        else {
            currentChar = '\0';
            eofReached = true;
        }
    }

    bool isKeyword(const MyString& word) const {
        const char* kw[] = { "procedure", "begin", "end", "var", "integer", "if", "then", "else" };
        for (int i = 0; i < 8; ++i) {
            if (word.equalsIgnoreCase(kw[i])) {
                return true;
            }
        }
        return false;
    }

    Token makeErrorToken(const MyString& ch, int startLine, int startCol,
        HashTable& ht, std::ofstream& log) {
        log << "[Лексическая ошибка] Строка " << startLine << ", позиция " << startCol
            << ": недопустимый символ '" << ch << "'.\n";
        ht.insertOrGet(ch, TOKEN_ERROR);

        Token tok;
        tok.type = TOKEN_ERROR;
        tok.lexeme = ch;
        tok.line = startLine;
        tok.column = startCol;
        return tok;
    }

public:
    explicit Lexer(std::ifstream& src)
        : input(src), line(1), column(0), currentChar('\0'), eofReached(false) {
        advanceChar();
    }

    Token nextToken(HashTable& ht, std::ofstream& log) {
        enum State {
            START,
            IN_WORD,
            IN_NUMBER,
            AFTER_COLON,
            AFTER_LT,
            DONE
        };

        State state = START;
        MyString lexeme;
        int startLine = line;
        int startCol = column;

        while (state != DONE) {
            switch (state) {
            case START: {
                if (eofReached) {
                    Token eofTok;
                    eofTok.type = TOKEN_EOF;
                    eofTok.lexeme = "EOF";
                    eofTok.line = line;
                    eofTok.column = column;
                    return eofTok;
                }
                if (std::isspace(static_cast<unsigned char>(currentChar))) {
                    advanceChar();
                    break;
                }
                startLine = line;
                startCol = column;

                if (std::isalpha(static_cast<unsigned char>(currentChar))) {
                    lexeme += currentChar;
                    advanceChar();
                    state = IN_WORD;
                }
                else if (std::isdigit(static_cast<unsigned char>(currentChar))) {
                    lexeme += currentChar;
                    advanceChar();
                    state = IN_NUMBER;
                }
                else if (currentChar == ':') {
                    lexeme += currentChar;
                    advanceChar();
                    state = AFTER_COLON;
                }
                else if (currentChar == '<') {
                    lexeme += currentChar;
                    advanceChar();
                    state = AFTER_LT;
                }
                else if (currentChar == '>' || currentChar == '+' ||
                    currentChar == '-' || currentChar == '=') {
                    lexeme += currentChar;
                    advanceChar();
                    ht.insertOrGet(lexeme, TOKEN_OPERATOR);
                    Token tok;
                    tok.type = TOKEN_OPERATOR;
                    tok.lexeme = lexeme;
                    tok.line = startLine;
                    tok.column = startCol;
                    return tok;
                }
                else if (currentChar == ';' || currentChar == ',' ||
                    currentChar == '(' || currentChar == ')') {
                    lexeme += currentChar;
                    advanceChar();
                    ht.insertOrGet(lexeme, TOKEN_DELIMITER);
                    Token tok;
                    tok.type = TOKEN_DELIMITER;
                    tok.lexeme = lexeme;
                    tok.line = startLine;
                    tok.column = startCol;
                    return tok;
                }
                else {
                    MyString bad;
                    bad += currentChar;
                    advanceChar();
                    return makeErrorToken(bad, startLine, startCol, ht, log);
                }
                break;
            }

            case IN_WORD: {
                if (!eofReached && std::isalpha(static_cast<unsigned char>(currentChar))) {
                    lexeme += currentChar;
                    advanceChar();
                }
                else {
                    TokenType t = isKeyword(lexeme) ? TOKEN_KEYWORD : TOKEN_IDENTIFIER;
                    ht.insertOrGet(lexeme, t);
                    Token tok;
                    tok.type = t;
                    tok.lexeme = lexeme;
                    tok.line = startLine;
                    tok.column = startCol;
                    return tok;
                }
                break;
            }

            case IN_NUMBER: {
                if (!eofReached && std::isdigit(static_cast<unsigned char>(currentChar))) {
                    lexeme += currentChar;
                    advanceChar();
                }
                else {
                    ht.insertOrGet(lexeme, TOKEN_CONSTANT);
                    Token tok;
                    tok.type = TOKEN_CONSTANT;
                    tok.lexeme = lexeme;
                    tok.line = startLine;
                    tok.column = startCol;
                    return tok;
                }
                break;
            }

            case AFTER_COLON: {
                if (!eofReached && currentChar == '=') {
                    lexeme += '=';
                    advanceChar();
                    ht.insertOrGet(lexeme, TOKEN_OPERATOR);
                    Token tok;
                    tok.type = TOKEN_OPERATOR;
                    tok.lexeme = lexeme;
                    tok.line = startLine;
                    tok.column = startCol;
                    return tok;
                }
                else {
                    ht.insertOrGet(lexeme, TOKEN_DELIMITER);
                    Token tok;
                    tok.type = TOKEN_DELIMITER;
                    tok.lexeme = lexeme;
                    tok.line = startLine;
                    tok.column = startCol;
                    return tok;
                }
            }

            case AFTER_LT: {
                if (!eofReached && currentChar == '>') {
                    lexeme += '>';
                    advanceChar();
                    ht.insertOrGet(lexeme, TOKEN_OPERATOR);
                    Token tok;
                    tok.type = TOKEN_OPERATOR;
                    tok.lexeme = lexeme;
                    tok.line = startLine;
                    tok.column = startCol;
                    return tok;
                }
                else {
                    ht.insertOrGet(lexeme, TOKEN_OPERATOR);
                    Token tok;
                    tok.type = TOKEN_OPERATOR;
                    tok.lexeme = lexeme;
                    tok.line = startLine;
                    tok.column = startCol;
                    return tok;
                }
            }

            case DONE:
                break;
            }
        }

        Token eofTok;
        eofTok.type = TOKEN_EOF;
        eofTok.lexeme = "EOF";
        eofTok.line = line;
        eofTok.column = column;
        return eofTok;
    }

    void tokenizeAll(TokenList& tokens, HashTable& ht, std::ofstream& log) {
        while (true) {
            Token t = nextToken(ht, log);
            tokens.push(t);
            if (t.type == TOKEN_EOF) {
                break;
            }
        }
    }
};

#endif