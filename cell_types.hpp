#pragma once

#include <cstdint>
#include <string>
#include <variant>

using cell_value = std::variant<
    std::monostate,
    std::int64_t,
    double,
    std::string
>;

enum class horizontal_align : std::uint8_t {
    left,
    center,
    right
};

enum class vertical_align : std::uint8_t {
    top,
    center,
    bottom
};

 struct cell_style {
    std::uint32_t background_color = 0xFFFFFF;
    std::uint32_t text_color = 0x000000;
    std::uint16_t font_size = 14;

    bool bold = false;
    bool italic = false;
    bool underline = false;

    horizontal_align horizontal = horizontal_align::left;
    vertical_align vertical = vertical_align::center;

    bool operator==(const cell_style& other) const = default;
 };
