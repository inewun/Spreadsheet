#include "spreadsheet.hpp"

#include <algorithm>
#include <bit>
#include <cstring>

std::uint64_t* Spreadsheet::cell_row::values() {
    return reinterpret_cast<std::uint64_t*>(data);
}

const std::uint64_t* Spreadsheet::cell_row::values() const {
    return reinterpret_cast<const std::uint64_t*>(data);
}

std::uint16_t* Spreadsheet::cell_row::columns() {
    return reinterpret_cast<std::uint16_t*>(data + capacity * sizeof(std::uint64_t));
}

const std::uint16_t* Spreadsheet::cell_row::columns() const {
    return reinterpret_cast<const std::uint16_t*>(data + capacity * sizeof(std::uint64_t));
}

Spreadsheet::value_type* Spreadsheet::cell_row::types() {
    return reinterpret_cast<value_type*>(data + capacity *
        (sizeof(std::uint64_t) + sizeof(std::uint16_t)));
}

const Spreadsheet::value_type* Spreadsheet::cell_row::types() const {
    return reinterpret_cast<const value_type*>(data + capacity *
        (sizeof(std::uint64_t) + sizeof(std::uint16_t)));
}

Spreadsheet::cell_row::~cell_row() {
    delete[] data;
}

Spreadsheet::cell_row::cell_row(cell_row&& other) noexcept
    : data(other.data), size(other.size), capacity(other.capacity) {
    other.data = nullptr;
    other.size = 0;
    other.capacity = 0;
}

Spreadsheet::cell_row& Spreadsheet::cell_row::operator=(cell_row&& other) noexcept {
    if (this != &other) {
        delete[] data;

        data = other.data;
        size = other.size;
        capacity = other.capacity;

        other.data = nullptr;
        other.size = 0;
        other.capacity = 0;
    }

    return *this;
}

void Spreadsheet::cell_row::reallocate(std::uint32_t new_capacity) {
    if (new_capacity == capacity || new_capacity < size) {
        return;
    }

    auto* new_data = new_capacity == 0 ? nullptr : new std::uint8_t[new_capacity * 11];

    if (size != 0) {
        std::memcpy(new_data, values(), size * sizeof(std::uint64_t));
        std::memcpy(new_data + new_capacity * sizeof(std::uint64_t), columns(),
            size * sizeof(std::uint16_t));
        std::memcpy(new_data + new_capacity * (sizeof(std::uint64_t) + sizeof(std::uint16_t)),
            types(), size * sizeof(value_type));
    }

    delete[] data;
    data = new_data;
    capacity = new_capacity;
}

void Spreadsheet::cell_row::grow() {
    // Для небольших строк уменьшаем лишнюю вместимость.
    const auto next = capacity == 0 ? 1 :
        capacity < 4 ? capacity * 2 :
        capacity < 32 ? capacity + 4 : capacity + capacity / 2;

    // const auto next = capacity == 0 ? 1 : capacity * 2;

    reallocate(std::min(next, static_cast<std::uint32_t>(UINT16_MAX) + 1));
}

void Spreadsheet::cell_row::compact() {
    if (size == 0 || capacity > size * 2) {
        reallocate(size);
    }
}

std::uint32_t Spreadsheet::cell_row::find_position(std::uint16_t col) const {
    if (size == 0) {
        return 0;
    }

    return static_cast<std::uint32_t>(
        std::lower_bound(columns(), columns() + size, col) - columns());
}

void Spreadsheet::cell_row::insert(std::uint16_t col, std::uint64_t value, value_type type) {
    const auto pos = find_position(col);

    if (pos < size && columns()[pos] == col) {
        values()[pos] = value;
        types()[pos] = type;
        return;
    }

    if (size == capacity) {
        grow();
    }

    if (pos < size) {
        std::memmove(values() + pos + 1, values() + pos, (size - pos) * sizeof(std::uint64_t));
        std::memmove(columns() + pos + 1, columns() + pos, (size - pos) * sizeof(std::uint16_t));
        std::memmove(types() + pos + 1, types() + pos, (size - pos) * sizeof(value_type));
    }

    values()[pos] = value;
    columns()[pos] = col;
    types()[pos] = type;
    ++size;
}

void Spreadsheet::cell_row::erase(std::uint32_t first, std::uint32_t last) {
    if (first == last) {
        return;
    }

    if (last < size) {
        std::memmove(values() + first, values() + last, (size - last) * sizeof(std::uint64_t));
        std::memmove(columns() + first, columns() + last, (size - last) * sizeof(std::uint16_t));
        std::memmove(types() + first, types() + last, (size - last) * sizeof(value_type));
    }

    size -= last - first;
    compact();
}

// ROW OPERATIONS
std::size_t Spreadsheet::find_row(std::uint32_t row) const {
    return std::lower_bound(rows_.begin(), rows_.end(), row,
        [](const row_entry& entry, std::uint32_t index) {
            return entry.index < index;
        }) - rows_.begin();
}

Spreadsheet::cell_row& Spreadsheet::get_or_create_row(std::uint32_t row) {
    const auto pos = find_row(row);

    if (pos == rows_.size() || rows_[pos].index != row) {
        rows_.insert(rows_.begin() + pos, row_entry{row, cell_row{}});
    }

    return rows_[pos].row;
}

void Spreadsheet::release_value(const cell_row& current, std::uint32_t pos) {
    if (current.types()[pos] == value_type::string) {
        string_pool_.release(static_cast<std::uint32_t>(current.values()[pos]));
    }
}

void Spreadsheet::erase_value(std::uint32_t row, std::uint32_t col) {
    if (col > UINT16_MAX) {
        return;
    }

    const auto row_pos = find_row(row);

    if (row_pos == rows_.size() || rows_[row_pos].index != row) {
        return;
    }

    auto& current = rows_[row_pos].row;
    const auto pos = current.find_position(static_cast<std::uint16_t>(col));

    if (pos == current.size || current.columns()[pos] != col) {
        return;
    }

    release_value(current, pos);
    current.erase(pos, pos + 1);

    if (current.size == 0) {
        rows_.erase(rows_.begin() + row_pos);
    }
}

// POINT STYLES
std::uint64_t Spreadsheet::make_cell_index(std::uint32_t row, std::uint32_t col) {
    return (static_cast<std::uint64_t>(row) << 32) | col;
}

std::size_t Spreadsheet::find_point(std::uint64_t index) const {
    return std::lower_bound(point_styles_.begin(), point_styles_.end(), index,
        [](const point_style& entry, std::uint64_t idx) {
            return entry.index < idx;
        }) - point_styles_.begin();
}

// RANGE STYLES
bool Spreadsheet::contains(const rectangle& area, std::uint32_t row, std::uint32_t col) {
    return row >= area.first_row &&
           row <= area.last_row &&
           col >= area.first_col &&
           col <= area.last_col;
}

bool Spreadsheet::intersects(const rectangle& a, const rectangle& b) {
    return a.first_row <= b.last_row &&
           a.last_row >= b.first_row &&
           a.first_col <= b.last_col &&
           a.last_col >= b.first_col;
}

std::uint32_t Spreadsheet::get_range_style_idx(std::uint32_t row, std::uint32_t col) const {
    for (auto entry = range_styles_.rbegin();
         entry != range_styles_.rend();
         ++entry) {
        if (contains(entry->area, row, col)) {
            return entry->style_idx;
        }
    }

    return 0;
}

void Spreadsheet::subtract_range(const range_style& original, const rectangle& cut,
    std::vector<range_style>& result) {
    const auto& area = original.area;
    const auto idx = original.style_idx;

    if (!intersects(area, cut)) {
        result.push_back(original);
        return;
    }

    const rectangle intersection{
        std::max(area.first_row, cut.first_row),
        std::max(area.first_col, cut.first_col),
        std::min(area.last_row, cut.last_row),
        std::min(area.last_col, cut.last_col)
    };

    // Верхняя часть.
    if (area.first_row < intersection.first_row) {
        result.push_back({{area.first_row, area.first_col,
            intersection.first_row - 1, area.last_col}, idx});
    }

    // Нижняя часть.
    if (area.last_row > intersection.last_row) {
        result.push_back({{intersection.last_row + 1, area.first_col,
            area.last_row, area.last_col}, idx});
    }

    // Левая часть.
    if (area.first_col < intersection.first_col) {
        result.push_back({{intersection.first_row, area.first_col,
            intersection.last_row, intersection.first_col - 1}, idx});
    }

    // Правая часть.
    if (area.last_col > intersection.last_col) {
        result.push_back({{intersection.first_row, intersection.last_col + 1,
            intersection.last_row, area.last_col}, idx});
    }
}

// VALUES
void Spreadsheet::set_value(std::uint32_t row, std::uint32_t col, cell_value value) {
    if (col > UINT16_MAX) {
        return;
    }

    if (std::holds_alternative<std::monostate>(value)) {
        erase_value(row, col);
        return;
    }

    auto& current = get_or_create_row(row);
    const auto pos = current.find_position(static_cast<std::uint16_t>(col));
    const bool exists = pos < current.size && current.columns()[pos] == col;

    // Выделяем память до изменения счётчиков ссылок.
    if (!exists && current.size == current.capacity) {
        current.grow();
    }

    std::uint64_t stored;
    value_type type;

    if (const auto* number = std::get_if<std::int64_t>(&value)) {
        stored = std::bit_cast<std::uint64_t>(*number);
        type = value_type::integer;
    } else if (const auto* real = std::get_if<double>(&value)) {
        stored = std::bit_cast<std::uint64_t>(*real);
        type = value_type::real;
    } else {
        stored = string_pool_.acquire(std::get<std::string>(value));
        type = value_type::string;
    }

    if (exists) {
        release_value(current, pos);
    }

    current.insert(static_cast<std::uint16_t>(col), stored, type);
}

cell_value Spreadsheet::get_value(std::uint32_t row, std::uint32_t col) const {
    if (col > UINT16_MAX) {
        return std::monostate{};
    }

    const auto row_pos = find_row(row);

    if (row_pos == rows_.size() || rows_[row_pos].index != row) {
        return std::monostate{};
    }

    const auto& current = rows_[row_pos].row;
    const auto pos = current.find_position(static_cast<std::uint16_t>(col));

    if (pos == current.size || current.columns()[pos] != col) {
        return std::monostate{};
    }

    switch (current.types()[pos]) {
        case value_type::integer:
            return std::bit_cast<std::int64_t>(current.values()[pos]);
        case value_type::real:
            return std::bit_cast<double>(current.values()[pos]);
        case value_type::string:
            return string_pool_.get(static_cast<std::uint32_t>(current.values()[pos]));
        default:
            return std::monostate{};
    }
}

// CLEARING
void Spreadsheet::clear_cell(std::uint32_t row, std::uint32_t col) {
    erase_value(row, col);
    set_style(row, col, cell_style{});
}

void Spreadsheet::clear_range(std::uint32_t first_row, std::uint32_t first_col,
    std::uint32_t last_row, std::uint32_t last_col) {
    if (first_row > last_row || first_col > last_col) {
        return;
    }

    if (first_col <= UINT16_MAX) {
        const auto start = find_row(first_row);
        std::size_t end = start;

        while (end < rows_.size() && rows_[end].index <= last_row) {
            auto& current = rows_[end].row;
            const auto first = current.find_position(static_cast<std::uint16_t>(first_col));
            const auto last = last_col >= UINT16_MAX ? current.size :
                current.find_position(static_cast<std::uint16_t>(last_col + 1));

            for (auto pos = first; pos < last; ++pos) {
                release_value(current, pos);
            }

            current.erase(first, last);
            ++end;
        }

        // Удаляем опустевшие строки за один проход.
        const auto removed = std::remove_if(rows_.begin() + start, rows_.begin() + end,
            [](const row_entry& entry) {
                return entry.row.size == 0;
            });

        rows_.erase(removed, rows_.begin() + end);

        if (rows_.capacity() > rows_.size() * 2 + 16) {
            rows_.shrink_to_fit();
        }
    }

    set_range_style(first_row, first_col, last_row, last_col, cell_style{});
}

// DIMENSIONS
std::uint16_t Spreadsheet::get_row_height(std::uint32_t row) const {
    return row_heights_.get(row);
}

void Spreadsheet::set_row_height(std::uint32_t row, std::uint16_t height) {
    row_heights_.set(row, height);
}

std::uint16_t Spreadsheet::get_col_width(std::uint32_t col) const {
    return col_widths_.get(col);
}

void Spreadsheet::set_col_width(std::uint32_t col, std::uint16_t width) {
    col_widths_.set(col, width);
}

// FORMATTING
void Spreadsheet::set_style(std::uint32_t row, std::uint32_t col, const cell_style& style) {
    const auto index = make_cell_index(row, col);
    const auto style_idx = style_pool_.acquire(style);
    const auto pos = find_point(index);
    const bool exists = pos < point_styles_.size() && point_styles_[pos].index == index;

    // Если стиль совпадает с диапазонным, отдельная запись не нужна.
    if (style_idx == get_range_style_idx(row, col)) {
        if (exists) {
            point_styles_.erase(point_styles_.begin() + pos);
        }
        return;
    }

    if (exists) {
        point_styles_[pos].style_idx = style_idx;
    } else {
        point_styles_.insert(point_styles_.begin() + pos, {index, style_idx});
    }
}

cell_style Spreadsheet::get_style(std::uint32_t row, std::uint32_t col) const {
    const auto index = make_cell_index(row, col);
    const auto pos = find_point(index);

    if (pos < point_styles_.size() && point_styles_[pos].index == index) {
        return style_pool_.get(point_styles_[pos].style_idx);
    }

    return style_pool_.get(get_range_style_idx(row, col));
}

void Spreadsheet::set_range_style(std::uint32_t first_row, std::uint32_t first_col,
    std::uint32_t last_row, std::uint32_t last_col, const cell_style& style) {
    if (first_row > last_row || first_col > last_col) {
        return;
    }

    const rectangle area{first_row, first_col, last_row, last_col};
    const auto style_idx = style_pool_.acquire(style);

    // Вырезаем пересечения из старых диапазонов.
    std::vector<range_style> updated;
    updated.reserve(range_styles_.size() + 4);

    for (const auto& range : range_styles_) {
        subtract_range(range, area, updated);
    }

    if (style_idx != 0) {
        updated.push_back({area, style_idx});
    }

    // Удаляем точечные стили внутри нового диапазона.
    const auto first = find_point(make_cell_index(first_row, 0));
    const auto last = last_row == UINT32_MAX ? point_styles_.size() :
        find_point(make_cell_index(last_row + 1, 0));

    const auto removed = std::remove_if(point_styles_.begin() + first,
        point_styles_.begin() + last, [&](const point_style& entry) {
            return contains(area, static_cast<std::uint32_t>(entry.index >> 32),
                static_cast<std::uint32_t>(entry.index));
        });

    point_styles_.erase(removed, point_styles_.begin() + last);
    range_styles_.swap(updated);

    if (point_styles_.capacity() > point_styles_.size() * 2 + 16) {
        point_styles_.shrink_to_fit();
    }
}
