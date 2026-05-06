cmake_minimum_required(VERSION 3.16)
project(cse321_project1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(cse321_project1
    src/main.cpp
    src/csv_loader.cpp
    src/btree.cpp
    src/bplustree.cpp
    src/bstartree.cpp
    src/tree_factory.cpp
    src/validator.cpp
    src/experiment.cpp
)

target_include_directories(cse321_project1 PRIVATE src)

add_executable(cse321_self_test
    tests/self_test.cpp
    src/csv_loader.cpp
    src/btree.cpp
    src/bplustree.cpp
    src/bstartree.cpp
    src/tree_factory.cpp
    src/validator.cpp
    src/experiment.cpp
)

target_include_directories(cse321_self_test PRIVATE src)

if(MSVC)
    target_compile_options(cse321_project1 PRIVATE /W4)
    target_compile_options(cse321_self_test PRIVATE /W4)
else()
    target_compile_options(cse321_project1 PRIVATE -Wall -Wextra -Wpedantic)
    target_compile_options(cse321_self_test PRIVATE -Wall -Wextra -Wpedantic)
endif()
