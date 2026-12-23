#pragma once

#include "cell_types.hpp"

#include <cstdint>
#include <string>
#include <vector>

// String Interning: одинаковые строки хранятся в одном экземпляре.
class StringPool {
public:
    std::uint32_t acquire(const std::string& value);
    void release(std::uint32_t idx);
    const std::string& get(std::uint32_t idx) const;

private:
    struct string_slot {
        std::string value;
        std::uint64_t ref_count = 0;
    };

    std::vector<string_slot> slots_;
};

class StylePool {
public:
    std::uint32_t acquire(const cell_style& style);
    cell_style get(std::uint32_t idx) const;

private:
    // id 0 всегда соответствует стилю по умолчанию
    std::vector<cell_style> styles_{cell_style{}};
};

// Храним только границы изменения размеров.
class DimensionStorage {
public:
    explicit DimensionStorage(std::uint16_t default_size);
    std::uint16_t get(std::uint32_t index) const;
    void set(std::uint32_t index, std::uint16_t size);

private:
    struct boundary {
        std::uint32_t index;
        std::uint16_t size;
    };

    std::uint16_t default_size_;
    std::vector<boundary> boundaries_;

    auto find(std::uint32_t index);
    void insert(std::uint32_t index, std::uint16_t size);
    void erase(std::uint32_t index);
};
