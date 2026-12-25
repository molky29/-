#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "Token.h"
#include <fstream>

struct HashEntry {
    MyString lexeme;
    TokenType type;
    bool occupied;
};

class HashTable {
private:
    HashEntry* buckets;
    int capacity;
    int count;
    bool overflowReported;

    int hash(const MyString& s) const {
        unsigned long h = 5381;
        const char* p = s.c_str();
        while (*p) {
            h = ((h << 5) + h) + static_cast<unsigned char>(*p);
            ++p;
        }
        return static_cast<int>(h % static_cast<unsigned long>(capacity));
    }

    bool expand() {
        int oldCap = capacity;
        HashEntry* oldBuckets = buckets;
        int newCap = oldCap * 2 + 1;
        HashEntry* newBuckets = new HashEntry[newCap];
        for (int i = 0; i < newCap; ++i) {
            newBuckets[i].occupied = false;
        }

        buckets = newBuckets;
        capacity = newCap;
        count = 0;

        for (int i = 0; i < oldCap; ++i) {
            if (oldBuckets[i].occupied) {
                insertOrGet(oldBuckets[i].lexeme, oldBuckets[i].type);
            }
        }
        delete[] oldBuckets;
        return true;
    }

public:
    HashTable(int initCap = 101)
        : buckets(new HashEntry[initCap]), capacity(initCap), count(0), overflowReported(false) {
        for (int i = 0; i < capacity; ++i) {
            buckets[i].occupied = false;
        }
    }

    ~HashTable() {
        delete[] buckets;
    }

    int findIndex(const MyString& lexeme) const {
        int start = hash(lexeme);
        int idx = start;
        int steps = 0;
        while (steps < capacity) {
            if (!buckets[idx].occupied) {
                return -1;
            }
            if (buckets[idx].lexeme.equalsIgnoreCase(lexeme)) {
                return idx;
            }
            idx = (idx + 1) % capacity;
            ++steps;
        }
        return -1;
    }

    int insertOrGet(const MyString& lexeme, TokenType type) {
        int existing = findIndex(lexeme);
        if (existing != -1) {
            return existing;
        }

        if (count * 10 >= capacity * 7) {
            expand();
        }

        int start = hash(lexeme);
        int idx = start;
        int steps = 0;
        while (steps < capacity && buckets[idx].occupied) {
            idx = (idx + 1) % capacity;
            ++steps;
        }

        if (steps >= capacity) {
            return -1;
        }

        buckets[idx].lexeme = lexeme;
        buckets[idx].type = type;
        buckets[idx].occupied = true;
        ++count;
        return idx;
    }

    void print(std::ofstream& out) const {
        out << "=== ÕÅØ-ÒÀÁËÈÖÀ ËÅÊÑÅÌ ===\n";
        out << "Òèï ëåêñåìû | Ëåêñåìà | Èíäåêñ â õåø-òàáëèöå\n";
        out << "-------------------------------------------\n";
        for (int i = 0; i < capacity; ++i) {
            if (buckets[i].occupied) {
                out << tokenTypeName(buckets[i].type) << " | "
                    << buckets[i].lexeme << " | " << i << "\n";
            }
        }
        out << "==========================\n\n";
    }
};

#endif