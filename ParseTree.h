#pragma once
#ifndef PARSETREE_H
#define PARSETREE_H

#include "MyString.h"
#include <fstream>

struct TreeNode {
    MyString label;
    int line;
    int column;
    TreeNode** children;
    int childCount;
    int childCap;

    explicit TreeNode(const MyString& lbl, int ln = 0, int col = 0)
        : label(lbl), line(ln), column(col), children(new TreeNode* [4]), childCount(0), childCap(4) {
    }

    ~TreeNode() {
        for (int i = 0; i < childCount; ++i) {
            delete children[i];
        }
        delete[] children;
    }

    void addChild(TreeNode* child) {
        if (!child) return;
        if (childCount >= childCap) {
            int nextCap = childCap * 2;
            TreeNode** nextArr = new TreeNode * [nextCap];
            for (int i = 0; i < childCount; ++i) {
                nextArr[i] = children[i];
            }
            delete[] children;
            children = nextArr;
            childCap = nextCap;
        }
        children[childCount++] = child;
    }
};

class ParseTree {
private:
    TreeNode* root;

    void printNode(const TreeNode* node, int depth, std::ofstream& out) const {
        if (!node) return;
        for (int i = 0; i < depth; ++i) {
            out << "  ";
        }
        out << "|-- " << node->label;
        if (node->line > 0) {
            out << " [ñòðîêà " << node->line << ", ïîç. " << node->column << "]";
        }
        out << "\n";
        for (int i = 0; i < node->childCount; ++i) {
            printNode(node->children[i], depth + 1, out);
        }
    }

public:
    ParseTree() : root(nullptr) {}

    ~ParseTree() {
        delete root;
    }

    void setRoot(TreeNode* r) {
        delete root;
        root = r;
    }

    const TreeNode* getRoot() const {
        return root;
    }

    void print(std::ofstream& out) const {
        out << "=== ÄÅÐÅÂÎ ÐÀÇÁÎÐÀ ===\n";
        if (!root) {
            out << "(äåðåâî ïóñòî)\n";
        }
        else {
            printNode(root, 0, out);
        }
        out << "======================\n\n";
    }
};

#endif