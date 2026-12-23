#pragma once
#include "Token.h"
#include <cstddef>
#include <limits>
#include <new>
#include <stdexcept>

class TokenStorage {
private:
    Token* data;
    std::size_t count;
    std::size_t capacity;

    bool grow() {
        if (capacity > std::numeric_limits<std::size_t>::max() / 2)
            return false;

        std::size_t newCapacity = (capacity == 0) ? 16 : capacity * 2;

        if (newCapacity > std::numeric_limits<std::size_t>::max() / sizeof(Token))
            return false;

        Token* newData = new (std::nothrow) Token[newCapacity];

        if (newData == nullptr)
            return false;

        try {
            for (std::size_t i = 0; i < count; ++i)
                newData[i] = data[i];
        }
        catch (...) {
            delete[] newData;
            return false;
        }

        delete[] data;
        data = newData;
        capacity = newCapacity;

        return true;
    }

public:
    TokenStorage() : data(nullptr), count(0), capacity(0) {}

    ~TokenStorage() {
        delete[] data;
    }

    TokenStorage(const TokenStorage&) = delete;
    TokenStorage& operator=(const TokenStorage&) = delete;

    bool add(const Token& token) {
        if (count == capacity && !grow())
            return false;

        try {
            data[count] = token;
        }
        catch (...) {
            return false;
        }

        ++count;
        return true;
    }

    std::size_t size() const { return count; }

    const Token& operator[](std::size_t index) const {
        if (index >= count)
            throw std::out_of_range("TokenStorage: index out of range");
        return data[index];
    }
};
