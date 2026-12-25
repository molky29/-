#pragma once
#ifndef SEMANTICANALYZER_H
#define SEMANTICANALYZER_H

#include "ParseTree.h"
#include "MyString.h"
#include <fstream>

struct DeclaredVar {
    MyString name;
    DeclaredVar* next;
};

class SemanticAnalyzer {
private:
    std::ofstream& out;
    DeclaredVar* symbols;
    MyString postfix;
    int labelCounter;
    bool hasErrors;

    bool isDeclared(const MyString& name) const {
        DeclaredVar* cur = symbols;
        while (cur) {
            if (cur->name.equalsIgnoreCase(name)) {
                return true;
            }
            cur = cur->next;
        }
        return false;
    }

    void addDeclaration(const MyString& name, int line, int col) {
        if (isDeclared(name)) {
            hasErrors = true;
            out << "[Семантическая ошибка] Строка " << line << ", позиция " << col
                << ": повторное объявление переменной '" << name << "'.\n";
            return;
        }
        DeclaredVar* node = new DeclaredVar;
        node->name = name;
        node->next = symbols;
        symbols = node;
    }

    void checkUsage(const MyString& name, int line, int col) {
        if (!isDeclared(name)) {
            hasErrors = true;
            out << "[Семантическая ошибка] Строка " << line << ", позиция " << col
                << ": использование необъявленной переменной '" << name << "'.\n";
        }
    }

    void emit(const MyString& item) {
        if (postfix.length() > 0) {
            postfix += " ";
        }
        postfix += item;
    }

    MyString newLabel() {
        ++labelCounter;
        char buf[32];
        int n = labelCounter;
        int i = 0;
        char rev[16];
        if (n == 0) {
            rev[i++] = '0';
        }
        else {
            while (n > 0) {
                rev[i++] = static_cast<char>('0' + (n % 10));
                n /= 10;
            }
        }
        buf[0] = 'L';
        int k = 1;
        for (int j = i - 1; j >= 0; --j) {
            buf[k++] = rev[j];
        }
        buf[k] = '\0';
        return MyString(buf);
    }

    bool extractIdName(const TreeNode* child, MyString& outName) const {
        if (!child) return false;
        const char* prefix = "Id -> ";
        if (child->label.length() > 6 &&
            child->label.c_str()[0] == prefix[0] &&
            child->label.c_str()[1] == prefix[1] &&
            child->label.c_str()[2] == prefix[2] &&
            child->label.c_str()[3] == prefix[3] &&
            child->label.c_str()[4] == prefix[4] &&
            child->label.c_str()[5] == prefix[5]) {
            outName = MyString(child->label.c_str() + 6);
            return true;
        }
        return false;
    }

    MyString extractTypeName(const TreeNode* typeNode) const {
        if (!typeNode) return MyString("");
        for (int i = 0; i < typeNode->childCount; ++i) {
            if (typeNode->children[i]->label.length() > 0) {
                return typeNode->children[i]->label;
            }
        }
        return MyString("");
    }

    void visitNode(const TreeNode* node) {
        if (!node) return;

        if (node->label == "Procedure") {
            for (int i = 0; i < node->childCount; ++i) {
                visitNode(node->children[i]);
            }
        }
        else if (node->label == "Descriptions") {
            for (int i = 0; i < node->childCount; ++i) {
                if (node->children[i]->label == "DescrList") {
                    visitDescrList(node->children[i]);
                }
            }
        }
        else if (node->label == "Operators") {
            visitOperators(node);
        }
        else {
            for (int i = 0; i < node->childCount; ++i) {
                visitNode(node->children[i]);
            }
        }
    }

    void visitDescrList(const TreeNode* node) {
        if (!node) return;
        for (int i = 0; i < node->childCount; ++i) {
            if (node->children[i]->label == "Descr") {
                visitDescr(node->children[i]);
            }
        }
    }

    void visitDescr(const TreeNode* node) {
        if (!node) return;

        const TreeNode* varListNode = nullptr;
        const TreeNode* typeNode = nullptr;

        for (int i = 0; i < node->childCount; ++i) {
            if (node->children[i]->label == "VarList") {
                varListNode = node->children[i];
            }
            else if (node->children[i]->label == "Type") {
                typeNode = node->children[i];
            }
        }

        if (varListNode) {
            for (int i = 0; i < varListNode->childCount; ++i) {
                const TreeNode* child = varListNode->children[i];
                MyString varName;
                if (extractIdName(child, varName)) {
                    addDeclaration(varName, child->line, child->column);
                    emit(varName);
                }
            }
        }

        MyString typeName = extractTypeName(typeNode);
        if (typeName.length() > 0) {
            emit(typeName);
        }
        emit("VAR");
    }

    void visitOperators(const TreeNode* node) {
        if (!node) return;
        for (int i = 0; i < node->childCount; ++i) {
            if (node->children[i]->label == "Op") {
                visitOp(node->children[i]);
            }
        }
    }

    void visitOp(const TreeNode* node) {
        if (!node || node->childCount == 0) return;

        const TreeNode* first = node->children[0];
        MyString varName;
        if (extractIdName(first, varName)) {
            checkUsage(varName, first->line, first->column);
            emit(varName);

            const TreeNode* exprNode = nullptr;
            for (int i = 1; i < node->childCount; ++i) {
                if (node->children[i]->label == "Expr") {
                    exprNode = node->children[i];
                    break;
                }
            }
            visitExpr(exprNode);
            emit(":=");
        }
        else if (first->label == "if") {
            const TreeNode* condNode = nullptr;
            TreeNode* opNodes[2] = { nullptr, nullptr };
            int opIdx = 0;

            for (int i = 1; i < node->childCount; ++i) {
                if (node->children[i]->label == "Condition") {
                    condNode = node->children[i];
                }
                else if (node->children[i]->label == "Op" && opIdx < 2) {
                    opNodes[opIdx++] = node->children[i];
                }
            }

            visitCondition(condNode);
            MyString lFalse = newLabel();
            emit(lFalse);
            emit("BF");

            visitOp(opNodes[0]);

            if (opNodes[1]) {
                MyString lEnd = newLabel();
                emit(lEnd);
                emit("BR");
                MyString lblFalseDef = lFalse;
                lblFalseDef += ":";
                emit(lblFalseDef);
                visitOp(opNodes[1]);
                MyString lblEndDef = lEnd;
                lblEndDef += ":";
                emit(lblEndDef);
            }
            else {
                MyString lblFalseDef = lFalse;
                lblFalseDef += ":";
                emit(lblFalseDef);
            }
        }
    }

    void visitExpr(const TreeNode* node) {
        if (!node) return;

        const TreeNode* simple = nullptr;
        const TreeNode* opNode = nullptr;
        const TreeNode* restExpr = nullptr;

        for (int i = 0; i < node->childCount; ++i) {
            if (node->children[i]->label == "SimpleExpr") {
                simple = node->children[i];
            }
            else if (node->children[i]->label == "+" || node->children[i]->label == "-") {
                opNode = node->children[i];
            }
            else if (node->children[i]->label == "Expr") {
                restExpr = node->children[i];
            }
        }

        visitSimpleExpr(simple);
        if (opNode && restExpr) {
            visitExpr(restExpr);
            emit(opNode->label);
        }
    }

    void visitSimpleExpr(const TreeNode* node) {
        if (!node) return;
        for (int i = 0; i < node->childCount; ++i) {
            const TreeNode* ch = node->children[i];
            MyString varName;
            if (ch->label == "Expr") {
                visitExpr(ch);
            }
            else if (extractIdName(ch, varName)) {
                checkUsage(varName, ch->line, ch->column);
                emit(varName);
            }
            else if (ch->label.length() > 8 && ch->label.c_str()[0] == 'C' && ch->label.c_str()[1] == 'o') {
                MyString num(ch->label.c_str() + 8);
                emit(num);
            }
        }
    }

    void visitCondition(const TreeNode* node) {
        if (!node) return;

        const TreeNode* left = nullptr;
        const TreeNode* relOpNode = nullptr;
        const TreeNode* right = nullptr;
        int exprCount = 0;

        for (int i = 0; i < node->childCount; ++i) {
            if (node->children[i]->label == "Expr") {
                if (exprCount == 0) left = node->children[i];
                else right = node->children[i];
                ++exprCount;
            }
            else if (node->children[i]->label == "RelationOperator") {
                relOpNode = node->children[i];
            }
        }

        visitExpr(left);
        visitExpr(right);
        if (relOpNode && relOpNode->childCount > 0) {
            emit(relOpNode->children[0]->label);
        }
    }

public:
    explicit SemanticAnalyzer(std::ofstream& outStream)
        : out(outStream), symbols(nullptr), postfix(""), labelCounter(0), hasErrors(false) {
    }

    ~SemanticAnalyzer() {
        DeclaredVar* cur = symbols;
        while (cur) {
            DeclaredVar* next = cur->next;
            delete cur;
            cur = next;
        }
    }

    void analyze(const ParseTree& tree) {
        out << "=== СЕМАНТИЧЕСКИЙ АНАЛИЗ ===\n";
        postfix = "";
        visitNode(tree.getRoot());
        out << "============================\n\n";

        out << "=== ПОСТФИКСНАЯ ЗАПИСЬ (ОПН) ===\n";
        out << postfix << "\n";
        out << "================================\n\n";
    }

    bool ok() const { return !hasErrors; }
};

#endif
