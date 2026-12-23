#pragma once

#include "cell_types.hpp"
#include "storage.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

class Spreadsheet {
private:
    // CELL STORAGE
    enum class value_type : std::uint8_t {
        integer,
        real,
        string
    };

    // Строка без данных занимает 16B на x86_64:
    // 8B - указатель, 4B - размер, 4B - вместимость.
    // SoA: 8B значение, 2B столбец, 1B тип на ячейку.
    struct cell_row {
        std::uint8_t* data = nullptr;
        std::uint32_t size = 0;
        std::uint32_t capacity = 0;

        // Один непрерывный участок памяти делится на три массива.
        std::uint64_t* values();
        const std::uint64_t* values() const;
        std::uint16_t* columns();
        const std::uint16_t* columns() const;
        value_type* types();
        const value_type* types() const;

        cell_row() = default;
        cell_row(const cell_row&) = delete;
        cell_row& operator=(const cell_row&) = delete;

        ~cell_row();
        cell_row(cell_row&& other) noexcept;
        cell_row& operator=(cell_row&& other) noexcept;

        void reallocate(std::uint32_t new_capacity);
        void grow();
        void compact();
        std::uint32_t find_position(std::uint16_t col) const;
        void insert(std::uint16_t col, std::uint64_t value, value_type type);

        // Удаляем непрерывный участок массивов одним сдвигом.
        void erase(std::uint32_t first, std::uint32_t last);
    };

    struct row_entry {
        std::uint32_t index;
        cell_row row;
    };

    // STYLE TYPES
    struct rectangle {
        std::uint32_t first_row;
        std::uint32_t first_col;
        std::uint32_t last_row;
        std::uint32_t last_col;
    };

    struct range_style {
        rectangle area;
        std::uint32_t style_idx;
    };

    struct point_style {
        std::uint64_t index;
        std::uint32_t style_idx;
    };

    // VALUE STORAGE
    std::vector<row_entry> rows_;
    StringPool string_pool_;

    // DIMENSION STORAGE
    DimensionStorage row_heights_{20};
    DimensionStorage col_widths_{100};

    // STYLE STORAGE
    StylePool style_pool_;
    std::vector<point_style> point_styles_;
    std::vector<range_style> range_styles_;

    // ROW OPERATIONS
    std::size_t find_row(std::uint32_t row) const;
    cell_row& get_or_create_row(std::uint32_t row);
    void release_value(const cell_row& current, std::uint32_t pos);
    void erase_value(std::uint32_t row, std::uint32_t col);

    // POINT STYLES
    static std::uint64_t make_cell_index(std::uint32_t row, std::uint32_t col);
    std::size_t find_point(std::uint64_t index) const;

    // RANGE STYLES
    static bool contains(const rectangle& area, std::uint32_t row, std::uint32_t col);
    static bool intersects(const rectangle& a, const rectangle& b);
    std::uint32_t get_range_style_idx(std::uint32_t row, std::uint32_t col) const;
    static void subtract_range(const range_style& original, const rectangle& cut,
        std::vector<range_style>& result);

public:
    // VALUES
    void set_value(std::uint32_t row, std::uint32_t col, cell_value value);
    cell_value get_value(std::uint32_t row, std::uint32_t col) const;

    // CLEARING
    void clear_cell(std::uint32_t row, std::uint32_t col);
    void clear_range(std::uint32_t first_row, std::uint32_t first_col,
        std::uint32_t last_row, std::uint32_t last_col);

    // DIMENSIONS
    std::uint16_t get_row_height(std::uint32_t row) const;
    void set_row_height(std::uint32_t row, std::uint16_t height);
    std::uint16_t get_col_width(std::uint32_t col) const;
    void set_col_width(std::uint32_t col, std::uint16_t width);

    // FORMATTING
    void set_style(std::uint32_t row, std::uint32_t col, const cell_style& style);
    cell_style get_style(std::uint32_t row, std::uint32_t col) const;
    void set_range_style(std::uint32_t first_row, std::uint32_t first_col,
        std::uint32_t last_row, std::uint32_t last_col, const cell_style& style);
};
