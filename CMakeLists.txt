cmake_minimum_required(VERSION 3.16)
project(csv_analyzer VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Compiler warning flags for better code quality
add_compile_options(-Wall -Wextra -Wpedantic)
if(MSVC)
    add_compile_options(/WX)
else()
    add_compile_options(-Werror=return-type)
endif()

# Define include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/include
)

# Create library from source files in src/ directory
add_library(csv_lib STATIC
    src/csv_parser.cpp
    src/transformer.cpp
    src/analyzer.cpp
    src/database.cpp
)

target_include_directories(csv_lib PUBLIC
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/include
)

# Create main executable
add_executable(csv_analyzer_main
    main.cpp
)

target_link_libraries(csv_analyzer_main PRIVATE csv_lib)

# Add tests directory if it exists
if(EXISTS "${CMAKE_SOURCE_DIR}/tests")
    enable_testing()
    
    # Test for CSV parser functionality
    add_executable(test_csv_parser
        tests/test_csv_parser.cpp
    )
    target_link_libraries(test_csv_parser PRIVATE csv_lib)
    add_test(NAME test_csv_parser COMMAND test_csv_parser)

    # Test for transformer operations
    if(EXISTS "${CMAKE_SOURCE_DIR}/tests/test_transformer.cpp")
        add_executable(test_transformer
            tests/test_transformer.cpp
        )
        target_link_libraries(test_transformer PRIVATE csv_lib)
        add_test(NAME test_transformer COMMAND test_transformer)
    endif()

    # Test for analyzer functionality (if exists)
    if(EXISTS "${CMAKE_SOURCE_DIR}/tests/test_analyzer.cpp")
        add_executable(test_analyzer
            tests/test_analyzer.cpp
        )
        target_link_libraries(test_analyzer PRIVATE csv_lib)
        add_test(NAME test_analyzer COMMAND test_analyzer)
    endif()

endif()