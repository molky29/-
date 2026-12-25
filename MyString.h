#ifndef MYSTRING_H
#define MYSTRING_H

#include <iostream>
#include <cstring>
#include <cctype>

class MyString {
private:
    char* data;
    size_t len;
    size_t cap;

    void reallocate(size_t newCap) {
        if (newCap < len + 1) {
            newCap = len + 1;
        }
        char* next = new char[newCap];
        if (data) {
            std::memcpy(next, data, len + 1);
            delete[] data;
        }
        else {
            next[0] = '\0';
        }
        data = next;
        cap = newCap;
    }

public:
    MyString() : data(new char[16]), len(0), cap(16) {
        data[0] = '\0';
    }

    MyString(const char* s) : data(nullptr), len(0), cap(16) {
        if (s) {
            len = std::strlen(s);
            cap = len + 16;
            data = new char[cap];
            std::memcpy(data, s, len + 1);
        }
        else {
            data = new char[cap];
            data[0] = '\0';
        }
    }

    MyString(const MyString& other) : data(new char[other.cap]), len(other.len), cap(other.cap) {
        std::memcpy(data, other.data, len + 1);
    }

    ~MyString() {
        delete[] data;
    }

    MyString& operator=(const MyString& other) {
        if (this != &other) {
            char* next = new char[other.cap];
            std::memcpy(next, other.data, other.len + 1);
            delete[] data;
            data = next;
            len = other.len;
            cap = other.cap;
        }
        return *this;
    }

    MyString& operator=(const char* s) {
        size_t newLen = s ? std::strlen(s) : 0;
        size_t newCap = newLen + 16;
        char* next = new char[newCap];
        if (s) {
            std::memcpy(next, s, newLen + 1);
        }
        else {
            next[0] = '\0';
        }
        delete[] data;
        data = next;
        len = newLen;
        cap = newCap;
        return *this;
    }

    MyString& operator+=(char c) {
        if (len + 2 > cap) {
            reallocate(cap * 2);
        }
        data[len++] = c;
        data[len] = '\0';
        return *this;
    }

    MyString& operator+=(const char* s) {
        if (!s) return *this;
        size_t addLen = std::strlen(s);
        if (len + addLen + 1 > cap) {
            reallocate((len + addLen + 1) * 2);
        }
        std::memcpy(data + len, s, addLen + 1);
        len += addLen;
        return *this;
    }

    MyString& operator+=(const MyString& other) {
        return (*this) += other.data;
    }

    bool operator==(const char* s) const {
        if (!s) return false;
        return std::strcmp(data, s) == 0;
    }

    bool operator==(const MyString& other) const {
        return std::strcmp(data, other.data) == 0;
    }

    bool operator!=(const char* s) const {
        return !(*this == s);
    }

    bool operator!=(const MyString& other) const {
        return !(*this == other);
    }

    bool equalsIgnoreCase(const char* s) const {
        if (!s) return false;
        size_t i = 0;
        while (i < len && s[i] != '\0') {
            if (std::tolower(static_cast<unsigned char>(data[i])) !=
                std::tolower(static_cast<unsigned char>(s[i]))) {
                return false;
            }
            ++i;
        }
        return i == len && s[i] == '\0';
    }

    bool equalsIgnoreCase(const MyString& other) const {
        return equalsIgnoreCase(other.data);
    }

    const char* c_str() const {
        return data;
    }

    size_t length() const {
        return len;
    }

    friend std::ostream& operator<<(std::ostream& os, const MyString& str) {
        return os << str.data;
    }
};

inline bool operator==(const char* lhs, const MyString& rhs) {
    return rhs == lhs;
}

inline bool operator!=(const char* lhs, const MyString& rhs) {
    return rhs != lhs;
}

#endif