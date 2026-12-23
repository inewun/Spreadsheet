cmake_minimum_required(VERSION 3.16)
project(Spreadsheet LANGUAGES CXX)

add_executable(spreadsheet
    main.cpp
    spreadsheet.cpp
    storage.cpp
)

target_compile_features(spreadsheet PRIVATE cxx_std_20)
set_target_properties(spreadsheet PROPERTIES CXX_EXTENSIONS OFF)

include(CTest)

if(BUILD_TESTING)
    add_test(NAME spreadsheet_tests COMMAND spreadsheet --test)
    add_test(NAME spreadsheet_benchmark COMMAND spreadsheet)
    set_tests_properties(spreadsheet_benchmark PROPERTIES
        PASS_REGULAR_EXPRESSION "Hash: 12572930549172693673[\r\n]"
    )
endif()
