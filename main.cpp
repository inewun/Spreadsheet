#ifdef NDEBUG
#undef NDEBUG
#endif

#include "spreadsheet.hpp"
#include "benchmark.hpp"

#include <iostream>
#include <string_view>

int main(int argc, char* argv[]) {
    if (argc == 1) {
        benchmark<Spreadsheet>();
    } else if (argc == 2 && std::string_view{argv[1]} == "--test") {
        test_spreadsheet<Spreadsheet>();
    } else {
        std::cerr << "Использование: " << argv[0] << " [--test]\n";
        return 1;
    }
}
