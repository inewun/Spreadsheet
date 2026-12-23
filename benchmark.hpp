#pragma once

#include "cell_types.hpp"

#include <bit>
#include <iostream>
#include <vector>
#include <string>
#include <variant>

#include <fstream>
#include <cstdint>
#include <cassert>

#include <iomanip>
#include <random>
#include <chrono>

 template<typename T>
 void print_sheet(const T& sheet) {
    std::ofstream out("sheet.html");

    if (!out) {
        std::cerr << "Не удалось создать sheet.html\n";
        return;
    }

    out << "<!doctype html><meta charset=\"utf-8\">"
           "<title>Spreadsheet</title>"
           "<style>table{border-collapse:collapse}"
           "td{border:1px solid #bbb;padding:4px}</style>"
           "<table>\n";

    for (std::uint32_t row = 0; row < 10; ++row) {
        out << "<tr style=\"height:"
            << sheet.get_row_height(row) << "px\">";

        for (std::uint32_t col = 0; col < 10; ++col) {
            const auto value = sheet.get_value(row, col);
            const auto style = sheet.get_style(row, col);

            out << "<td style=\"width:"
                << sheet.get_col_width(col) << "px;"

                << "background-color:#"
                << std::hex << std::setw(6) << std::setfill('0')
                << style.background_color << ";"

                << "color:#"
                << std::setw(6) << std::setfill('0')
                << style.text_color << ";"
                << std::dec << std::setfill(' ')

                << "font-size:" << style.font_size << "px;"
                << "font-weight:" << (style.bold ? "bold" : "normal") << ";"
                << "font-style:" << (style.italic ? "italic" : "normal") << ";"
                << "font-decoration:" << (style.underline ? "underline" : "none") << ";";

            switch (style.horizontal) {
                case horizontal_align::left:
                    out << "text-align:left;";
                    break;
                case horizontal_align::center:
                    out << "text-align:center;";
                    break;
                case horizontal_align::right:
                    out << "text-align:right;";
                    break;
            }

            switch (style.vertical) {
                case vertical_align::top:
                    out << "vertical-align:top;";
                    break;
                case vertical_align::center:
                    out << "vertical-align:middle;";
                    break;
                case vertical_align::bottom:
                    out << "vertical-align:bottom;";
                    break;
            }

            out << "\">";

            if (const auto* number = std::get_if<std::int64_t>(&value)) {
                out << *number;
            } else if (const auto* real = std::get_if<double>(&value)) {
                out << *real;
            } else if (const auto* text = std::get_if<std::string>(&value)) {
                for (char ch : *text) {
                    switch (ch) {
                        case '&': out << "&amp;"; break;
                        case '<': out << "&lt;"; break;
                        case '>': out << "&gt;"; break;
                        default: out << ch; break;
                    }
                }
            }

            out << "</td>";
        }

        out << "</tr>\n";
    }

    out << "</table>\n";
}

template<typename T>
void test_spreadsheet() {
    T sheet;

    // Пустая ячейка.
    assert(std::holds_alternative<std::monostate>(
        sheet.get_value(0, 0)
    ));

    // Целое число.
    sheet.set_value(0, 0, std::int64_t{51});
    assert(std::get<std::int64_t>(
        sheet.get_value(0, 0)
    ) == 51);

    // Строка.
    sheet.set_value(0, 0, "Hello");
    assert(std::get<std::string>(
        sheet.get_value(0, 0)
    ) == "Hello");

    // Повторяющаяся строка.
    sheet.set_value(0, 1, "Hello");

    sheet.clear_cell(0, 0);

    assert(std::get<std::string>(
        sheet.get_value(0, 1)
    ) == "Hello");

    sheet.clear_cell(0, 1);

    // Повторное использование ID строки.
    sheet.set_value(0, 0, "New string");

    assert(std::get<std::string>(
        sheet.get_value(0, 0)
    ) == "New string");

    // Вещественное число.
    sheet.set_value(0, 1, 3.14);

    assert(std::get<double>(
        sheet.get_value(0, 1)
    ) == 3.14);

    // Размеры по умолчанию.
    assert(sheet.get_row_height(0) == 20);
    assert(sheet.get_col_width(0) == 100);

    // Изменение размеров.
    sheet.set_row_height(0, 60);
    sheet.set_col_width(0, 200);

    assert(sheet.get_row_height(0) == 60);
    assert(sheet.get_col_width(0) == 200);

    // Последовательность одинаковых размеров.
    for (std::uint32_t row = 10; row < 100; ++row) {
        sheet.set_row_height(row, 28);
    }

    assert(sheet.get_row_height(10) == 28);
    assert(sheet.get_row_height(99) == 28);
    assert(sheet.get_row_height(100) == 20);

    sheet.set_row_height(50, 45);

    assert(sheet.get_row_height(49) == 28);
    assert(sheet.get_row_height(50) == 45);
    assert(sheet.get_row_height(51) == 28);

    // Создание стилей.
    cell_style yellow_style;
    yellow_style.background_color = 0xFFFF00;
    yellow_style.bold = true;
    yellow_style.font_size = 18;

    cell_style blue_style;
    blue_style.background_color = 0x0000FF;
    blue_style.text_color = 0xFFFFFF;
    blue_style.italic = true;
    blue_style.underline = true;
    blue_style.horizontal = horizontal_align::center;
    blue_style.vertical = vertical_align::bottom;

    // Стиль по умолчанию.
    assert(sheet.get_style(2, 2) == cell_style{});

    // Точечный стиль.
    sheet.set_style(2, 2, yellow_style);

    assert(sheet.get_style(2, 2) == yellow_style);

    // Диапазон перекрывает точечный стиль.
    sheet.set_range_style(0, 0, 4, 4, blue_style);

    assert(sheet.get_style(2, 2) == blue_style);
    assert(sheet.get_style(4, 4) == blue_style);
    assert(sheet.get_style(5, 5) == cell_style{});

    // Точечный стиль перекрывает диапазон.
    sheet.set_style(2, 2, yellow_style);

    assert(sheet.get_style(2, 2) == yellow_style);

    // Очистка отдельной ячейки.
    sheet.set_value(2, 2, std::int64_t{100});
    sheet.clear_cell(2, 2);

    assert(sheet.get_style(2, 2) == cell_style{});

    assert(std::holds_alternative<std::monostate>(
        sheet.get_value(2, 2)
    ));

    assert(sheet.get_style(2, 3) == blue_style);

    // Перекрытие диапазонов.
    sheet.set_range_style(1, 1, 3, 3, yellow_style);

    assert(sheet.get_style(2, 2) == yellow_style);
    assert(sheet.get_style(0, 0) == blue_style);
    assert(sheet.get_style(4, 4) == blue_style);

    // Очистка внутри диапазона.
    sheet.clear_range(1, 1, 3, 3);

    assert(sheet.get_style(2, 2) == cell_style{});
    assert(sheet.get_style(0, 0) == blue_style);
    assert(sheet.get_style(4, 4) == blue_style);

    // Полная очистка.
    sheet.clear_range(0, 0, 4, 4);

    for (std::uint32_t row = 0; row < 5; ++row) {
        for (std::uint32_t col = 0; col < 5; ++col) {
            assert(sheet.get_style(row, col) == cell_style{});

            assert(std::holds_alternative<std::monostate>(
                sheet.get_value(row, col)
            ));
        }
    }

    // Размеры не должны измениться.
    assert(sheet.get_row_height(0) == 60);
    assert(sheet.get_col_width(0) == 200);

    // Сброс размеров.
    sheet.set_row_height(0, 20);
    sheet.set_col_width(0, 100);

    assert(sheet.get_row_height(0) == 20);
    assert(sheet.get_col_width(0) == 100);

    // Границы блоков.
    sheet.set_value(15, 15, std::int64_t{11});
    sheet.set_value(16, 16, std::int64_t{22});

    assert(std::get<std::int64_t>(
        sheet.get_value(15, 15)
    ) == 11);

    assert(std::get<std::int64_t>(
        sheet.get_value(16, 16)
    ) == 22);

    sheet.clear_range(15, 15, 16, 16);

    assert(std::holds_alternative<std::monostate>(
        sheet.get_value(15, 15)
    ));

    assert(std::holds_alternative<std::monostate>(
        sheet.get_value(16, 16)
    ));

    // Край листа.
    sheet.set_value(
        1048575,
        16383,
        std::int64_t{123}
    );

    assert(std::get<std::int64_t>(
        sheet.get_value(1048575, 16383)
    ) == 123);

    // Форматирование четырех целых столбцов.
    sheet.set_range_style(
        0, 0, 1048575, 3,
        blue_style
    );

    assert(sheet.get_style(1048575, 3) == blue_style);
    assert(sheet.get_style(1048575, 4) == cell_style{});

    // Частичная очистка большого диапазона.
    sheet.clear_range(1, 0, 8000, 19);

    assert(sheet.get_style(100, 2) == cell_style{});
    assert(sheet.get_style(8001, 2) == blue_style);
    assert(sheet.get_style(0, 2) == blue_style);

    std::cout << "Все тесты пройдены\n";
}

template<typename T>
void benchmark() {
    T sheet;
    std::mt19937 rng(42);

    cell_style styles[5];

    styles[0].background_color = 0xDDEEFF;

    styles[1].background_color = 0x224488;
    styles[1].text_color = 0xFFFFFF;
    styles[1].bold = true;

    styles[2].background_color = 0xEEEEEE;

    styles[3].background_color = 0xFFFF00;
    styles[3].italic = true;

    styles[4].background_color = 0xFFAAAA;
    styles[4].underline = true;

    std::vector<std::string> phrases;

    for (int i = 0; i < 100; ++i) {
        phrases.push_back(
            "Spreadsheet benchmark phrase number "
            + std::to_string(i)
        );
    }

    auto start = std::chrono::steady_clock::now();

    auto checkpoint = [&](int stage) {
        const auto now = std::chrono::steady_clock::now();

        std::cout << "Stage " << stage << ": "
                  << std::chrono::duration<double>(now - start).count()
                  << " s" << std::endl;
    };

    // Этап 1. Пустой лист и сетка.

    for (std::uint32_t row = 0; row < 150000; ++row) {
        sheet.set_row_height(row, 28);
    }

    for (std::uint32_t col = 0; col < 1000; ++col) {
        sheet.set_col_width(col, 160);
    }

    sheet.set_range_style(
        0, 0, 1048575, 3, styles[0]
    );

    checkpoint(1);

    // Этап 2. Плотный импорт.

    for (std::uint32_t row = 0; row < 25000; ++row) {
        for (std::uint32_t col = 0; col < 20; ++col) {
            if ((row + col) % 2 == 0) {
                sheet.set_value(
                    row, col,
                    std::int64_t{row * 20 + col}
                );
            } else {
                sheet.set_value(
                    row, col,
                    phrases[rng() % 100]
                );
            }
        }
    }

    sheet.set_range_style(0, 0, 0, 19, styles[1]);

    for (std::uint32_t i = 0; i < 5000; ++i) {
        const auto row = i * 2 + 1;

        sheet.set_range_style(
            row, 0, row, 19, styles[2]
        );
    }

    for (int i = 0; i < 25000; ++i) {
        const auto row = rng() % 25000;
        const auto col = rng() % 20;

        sheet.set_style(row, col, styles[3]);
    }

    checkpoint(2);

    // Этап 3. Разреженные данные.

    for (int i = 0; i < 20000; ++i) {
        const auto row = rng() % 1048576;
        const auto col = rng() % 16384;

        sheet.set_value(row, col, std::int64_t{i});
        sheet.set_style(row, col, styles[4]);

        sheet.set_row_height(row, 45);
        sheet.set_col_width(col, 220);
    }

    checkpoint(3);

    // Этап 4. Массовая очистка.

    sheet.clear_range(1, 0, 8000, 19);

    for (std::uint32_t i = 0; i < 250000; ++i) {
        const auto row = 8001 + i / 20;
        const auto col = i % 20;

        sheet.clear_cell(row, col);
    }

    for (std::uint32_t row = 0; row < 140000; ++row) {
        sheet.set_row_height(row, 20);
    }

    for (std::uint32_t col = 0; col < 900; ++col) {
        sheet.set_col_width(col, 100);
    }

    checkpoint(4);

    // Этап 5. Повторная нагрузка.

    for (std::uint32_t i = 0; i < 50000; ++i) {
        const auto row = 30000 + i / 20;
        const auto col = i % 20;

        sheet.set_value(
            row, col,
            phrases[rng() % 100]
        );
    }

    for (int i = 0; i < 1000; ++i) {
        const auto row = rng() % 100000;
        const auto col = rng() % 1000;

        sheet.set_range_style(
            row, col,
            row + 99, col + 9,
            styles[rng() % 5]
        );
    }

    checkpoint(5);

    // Этап 6. Контрольная сверка.

    std::uint64_t hash = 14695981039346656037ULL;

    auto mix = [&](std::uint64_t value) {
        hash ^= value;
        hash *= 1099511628211ULL;
    };

    auto hash_cell = [&](std::uint32_t row, std::uint32_t col) {
        const auto value = sheet.get_value(row, col);
        const auto style = sheet.get_style(row, col);

        mix(value.index());

        if (const auto* number =
                std::get_if<std::int64_t>(&value)) {
            mix(static_cast<std::uint64_t>(*number));
        } else if (const auto* real =
                       std::get_if<double>(&value)) {
            mix(std::bit_cast<std::uint64_t>(*real));
        } else if (const auto* text =
                       std::get_if<std::string>(&value)) {
            mix(text->size());

            for (unsigned char ch : *text) {
                mix(ch);
            }
        }

        mix(style.background_color);
        mix(style.text_color);
        mix(style.font_size);
        mix(style.bold);
        mix(style.italic);
        mix(style.underline);
        mix(static_cast<std::uint8_t>(style.horizontal));
        mix(static_cast<std::uint8_t>(style.vertical));

        mix(sheet.get_row_height(row));
        mix(sheet.get_col_width(col));
    };

    // Проверяем плотный блок и очищенные области.

    for (std::uint32_t row = 0; row < 25000; ++row) {
        for (std::uint32_t col = 0; col < 20; ++col) {
            hash_cell(row, col);
        }
    }

    // Проверяем случайные координаты.

    for (int i = 0; i < 20000; ++i) {
        const auto row = rng() % 1048576;
        const auto col = rng() % 16384;

        hash_cell(row, col);
    }

    // Проверяем границы листа.

    hash_cell(0, 0);
    hash_cell(0, 16383);
    hash_cell(1048575, 0);
    hash_cell(1048575, 16383);

    checkpoint(6);

    std::cout << "Hash: " << hash << '\n';
}
