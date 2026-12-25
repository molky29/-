#ifndef PARSER_H
#define PARSER_H

#include "Token.h"
#include "ParseTree.h"
#include <fstream>

class Parser {
private:
    const TokenList& tokens;
    int pos;
    std::ofstream& out;
    bool hasErrors;

    bool isAtEnd() const {
        return pos >= tokens.size() || tokens.at(pos).type == TOKEN_EOF;
    }

    const Token& peek() const {
        if (pos < tokens.size()) {
            return tokens.at(pos);
        }
        return tokens.at(tokens.size() - 1);
    }

    const Token& consume() {
        const Token& tok = peek();
        if (!isAtEnd()) {
            ++pos;
        }
        return tok;
    }

    void syntaxError(const char* expected, const Token& actual) {
        hasErrors = true;
        out << "[Синтаксическая ошибка] Строка " << actual.line << ", позиция " << actual.column
            << ": ожидалось " << expected << ", обнаружено '" << actual.lexeme << "'.\n";
    }

    void skipToSync(const char* sync1, const char* sync2) {
        while (!isAtEnd()) {
            const Token& cur = peek();
            if ((sync1 && cur.lexeme.equalsIgnoreCase(sync1)) ||
                (sync2 && cur.lexeme.equalsIgnoreCase(sync2)) ||
                cur.lexeme.equalsIgnoreCase("end")) {
                return;
            }
            ++pos;
        }
    }

    TreeNode* parseProcedure() {
        TreeNode* node = new TreeNode("Procedure");
        node->addChild(parseBegin());
        node->addChild(parseDescriptions());
        node->addChild(parseOperators());

        const Token& t = peek();
        if (t.type == TOKEN_KEYWORD && t.lexeme.equalsIgnoreCase("end")) {
            consume();
            node->addChild(new TreeNode("End -> end", t.line, t.column));
        }
        else {
            syntaxError("ключевое слово 'end'", t);
            node->addChild(new TreeNode("End -> <ошибка>"));
        }
        return node;
    }

    TreeNode* parseBegin() {
        TreeNode* node = new TreeNode("Begin");

        const Token& t1 = peek();
        if (t1.type == TOKEN_KEYWORD && t1.lexeme.equalsIgnoreCase("procedure")) {
            consume();
            node->addChild(new TreeNode("procedure", t1.line, t1.column));
        }
        else {
            syntaxError("ключевое слово 'procedure'", t1);
            skipToSync(";", "begin");
        }

        TreeNode* procNameNode = new TreeNode("ProcedureName");
        const Token& t2 = peek();
        if (t2.type == TOKEN_IDENTIFIER) {
            consume();
            MyString lbl = "Id -> ";
            lbl += t2.lexeme;
            procNameNode->addChild(new TreeNode(lbl, t2.line, t2.column));
        }
        else {
            syntaxError("имя процедуры (Id)", t2);
            procNameNode->addChild(new TreeNode("Id -> <ошибка>"));
        }
        node->addChild(procNameNode);

        const Token& t3 = peek();
        if (t3.type == TOKEN_DELIMITER && t3.lexeme == ";") {
            consume();
            node->addChild(new TreeNode(";", t3.line, t3.column));
        }
        else {
            syntaxError("разделитель ';'", t3);
        }

        const Token& t4 = peek();
        if (t4.type == TOKEN_KEYWORD && t4.lexeme.equalsIgnoreCase("begin")) {
            consume();
            node->addChild(new TreeNode("begin", t4.line, t4.column));
        }
        else {
            syntaxError("ключевое слово 'begin'", t4);
        }

        return node;
    }

    TreeNode* parseDescriptions() {
        TreeNode* node = new TreeNode("Descriptions");
        const Token& t = peek();
        if (t.type == TOKEN_KEYWORD && t.lexeme.equalsIgnoreCase("var")) {
            consume();
            node->addChild(new TreeNode("var", t.line, t.column));
            node->addChild(parseDescrList());
        }
        else {
            syntaxError("ключевое слово 'var'", t);
            skipToSync(";", "end");
        }
        return node;
    }

    TreeNode* parseDescrList() {
        TreeNode* node = new TreeNode("DescrList");
        node->addChild(parseDescr());

        while (!isAtEnd() && peek().type == TOKEN_IDENTIFIER) {
            const Token& lookahead = (pos + 1 < tokens.size()) ? tokens.at(pos + 1) : peek();
            if (lookahead.lexeme == "," || lookahead.lexeme == ":") {
                node->addChild(parseDescr());
            }
            else {
                break;
            }
        }
        return node;
    }

    TreeNode* parseDescr() {
        TreeNode* node = new TreeNode("Descr");
        node->addChild(parseVarList());

        const Token& tColon = peek();
        if (tColon.type == TOKEN_DELIMITER && tColon.lexeme == ":") {
            consume();
            node->addChild(new TreeNode(":", tColon.line, tColon.column));
        }
        else {
            syntaxError("разделитель ':'", tColon);
            skipToSync(";", "end");
            return node;
        }

        node->addChild(parseType());

        const Token& tSemi = peek();
        if (tSemi.type == TOKEN_DELIMITER && tSemi.lexeme == ";") {
            consume();
            node->addChild(new TreeNode(";", tSemi.line, tSemi.column));
        }
        else {
            syntaxError("разделитель ';'", tSemi);
        }

        return node;
    }

    TreeNode* parseVarList() {
        TreeNode* node = new TreeNode("VarList");
        const Token& tId = peek();
        if (tId.type == TOKEN_IDENTIFIER) {
            consume();
            MyString lbl = "Id -> ";
            lbl += tId.lexeme;
            node->addChild(new TreeNode(lbl, tId.line, tId.column));
        }
        else {
            syntaxError("идентификатор (Id)", tId);
            return node;
        }

        while (!isAtEnd() && peek().type == TOKEN_DELIMITER && peek().lexeme == ",") {
            const Token& tComma = consume();
            node->addChild(new TreeNode(",", tComma.line, tComma.column));

            const Token& tNext = peek();
            if (tNext.type == TOKEN_IDENTIFIER) {
                consume();
                MyString lbl = "Id -> ";
                lbl += tNext.lexeme;
                node->addChild(new TreeNode(lbl, tNext.line, tNext.column));
            }
            else {
                syntaxError("идентификатор (Id) после ','", tNext);
                break;
            }
        }
        return node;
    }

    TreeNode* parseType() {
        TreeNode* node = new TreeNode("Type");
        const Token& t = peek();
        if (t.type == TOKEN_KEYWORD && t.lexeme.equalsIgnoreCase("integer")) {
            consume();
            node->addChild(new TreeNode("integer", t.line, t.column));
        }
        else {
            syntaxError("тип 'integer'", t);
        }
        return node;
    }

    TreeNode* parseOperators() {
        TreeNode* node = new TreeNode("Operators");
        node->addChild(parseOp());

        while (!isAtEnd()) {
            const Token& t = peek();
            if (t.type == TOKEN_IDENTIFIER ||
                (t.type == TOKEN_KEYWORD && t.lexeme.equalsIgnoreCase("if"))) {
                node->addChild(parseOp());
            }
            else if (t.type == TOKEN_KEYWORD &&
                (t.lexeme.equalsIgnoreCase("end") || t.lexeme.equalsIgnoreCase("else"))) {
                break;
            }
            else {
                syntaxError("начало оператора (Id или 'if')", t);
                skipToSync(";", "else");
                if (!isAtEnd() && peek().lexeme == ";") {
                    consume();
                }
            }
        }
        return node;
    }

    TreeNode* parseOp() {
        TreeNode* node = new TreeNode("Op");
        const Token& t = peek();

        if (t.type == TOKEN_IDENTIFIER) {
            consume();
            MyString idLbl = "Id -> ";
            idLbl += t.lexeme;
            node->addChild(new TreeNode(idLbl, t.line, t.column));

            const Token& tAssign = peek();
            if (tAssign.type == TOKEN_OPERATOR && tAssign.lexeme == ":=") {
                consume();
                node->addChild(new TreeNode(":=", tAssign.line, tAssign.column));
            }
            else {
                syntaxError("оператор ':='", tAssign);
                skipToSync(";", "else");
                return node;
            }

            node->addChild(parseExpr());

            const Token& tSemi = peek();
            if (tSemi.type == TOKEN_DELIMITER && tSemi.lexeme == ";") {
                consume();
                node->addChild(new TreeNode(";", tSemi.line, tSemi.column));
            }
            else {
                syntaxError("разделитель ';'", tSemi);
            }
        }
        else if (t.type == TOKEN_KEYWORD && t.lexeme.equalsIgnoreCase("if")) {
            consume();
            node->addChild(new TreeNode("if", t.line, t.column));

            bool hasParen = false;
            if (!isAtEnd() && peek().type == TOKEN_DELIMITER && peek().lexeme == "(") {
                const Token& tLp = consume();
                node->addChild(new TreeNode("(", tLp.line, tLp.column));
                hasParen = true;
            }

            node->addChild(parseCondition());

            if (hasParen) {
                const Token& tRp = peek();
                if (tRp.type == TOKEN_DELIMITER && tRp.lexeme == ")") {
                    consume();
                    node->addChild(new TreeNode(")", tRp.line, tRp.column));
                }
                else {
                    syntaxError("закрывающую скобку ')'", tRp);
                }
            }

            const Token& tThen = peek();
            if (tThen.type == TOKEN_KEYWORD && tThen.lexeme.equalsIgnoreCase("then")) {
                consume();
                node->addChild(new TreeNode("then", tThen.line, tThen.column));
            }
            else {
                syntaxError("ключевое слово 'then'", tThen);
            }

            node->addChild(parseOp());

            if (!isAtEnd() && peek().type == TOKEN_KEYWORD && peek().lexeme.equalsIgnoreCase("else")) {
                const Token& tElse = consume();
                node->addChild(new TreeNode("else", tElse.line, tElse.column));
                node->addChild(parseOp());
            }
        }
        else {
            syntaxError("оператор присваивания или 'if'", t);
            skipToSync(";", "else");
            if (!isAtEnd() && peek().lexeme == ";") {
                consume();
            }
        }

        return node;
    }

    TreeNode* parseExpr() {
        TreeNode* node = new TreeNode("Expr");
        node->addChild(parseSimpleExpr());

        if (!isAtEnd() && peek().type == TOKEN_OPERATOR &&
            (peek().lexeme == "+" || peek().lexeme == "-")) {
            const Token& opTok = consume();
            node->addChild(new TreeNode(opTok.lexeme, opTok.line, opTok.column));
            node->addChild(parseExpr());
        }
        return node;
    }

    TreeNode* parseSimpleExpr() {
        TreeNode* node = new TreeNode("SimpleExpr");
        const Token& t = peek();

        if (t.type == TOKEN_IDENTIFIER) {
            consume();
            MyString lbl = "Id -> ";
            lbl += t.lexeme;
            node->addChild(new TreeNode(lbl, t.line, t.column));
        }
        else if (t.type == TOKEN_CONSTANT) {
            consume();
            MyString lbl = "Const -> ";
            lbl += t.lexeme;
            node->addChild(new TreeNode(lbl, t.line, t.column));
        }
        else if (t.type == TOKEN_DELIMITER && t.lexeme == "(") {
            consume();
            node->addChild(new TreeNode("(", t.line, t.column));
            node->addChild(parseExpr());
            const Token& tRp = peek();
            if (tRp.type == TOKEN_DELIMITER && tRp.lexeme == ")") {
                consume();
                node->addChild(new TreeNode(")", tRp.line, tRp.column));
            }
            else {
                syntaxError("закрывающую скобку ')'", tRp);
            }
        }
        else {
            syntaxError("идентификатор, константу или '(' Expr ')'", t);
        }
        return node;
    }

    TreeNode* parseCondition() {
        TreeNode* node = new TreeNode("Condition");
        node->addChild(parseExpr());
        node->addChild(parseRelationOperator());
        node->addChild(parseExpr());
        return node;
    }

    TreeNode* parseRelationOperator() {
        TreeNode* node = new TreeNode("RelationOperator");
        const Token& t = peek();
        if (t.type == TOKEN_OPERATOR &&
            (t.lexeme == "=" || t.lexeme == "<>" || t.lexeme == ">" || t.lexeme == "<")) {
            consume();
            node->addChild(new TreeNode(t.lexeme, t.line, t.column));
        }
        else {
            syntaxError("оператор отношения (=, <>, >, <)", t);
        }
        return node;
    }

public:
    Parser(const TokenList& tokenList, std::ofstream& outStream)
        : tokens(tokenList), pos(0), out(outStream), hasErrors(false) {
    }

    void parse(ParseTree& tree) {
        out << "=== СИНТАКСИЧЕСКИЙ АНАЛИЗ ===\n";
        TreeNode* root = parseProcedure();
        if (!isAtEnd()) {
            syntaxError("конец программы (EOF)", peek());
        }
        tree.setRoot(root);
        out << "==============================\n\n";
    }

    bool ok() const { return !hasErrors; }
};

#endif