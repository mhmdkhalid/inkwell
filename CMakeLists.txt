cmake_minimum_required(VERSION 3.21)
project(inkwell VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Test)
qt_standard_project_setup()

# ---------------------------------------------------------------------------
# inkwell_core -- pure C++, deliberately NO Qt dependency.
# Keeping the search logic free of Qt is what makes it unit-testable without a
# GUI, and keeps the dependency direction one-way: ui -> core, never core -> ui.
# ---------------------------------------------------------------------------
add_library(inkwell_core STATIC
    src/core/Tokenizer.cpp
    src/core/InvertedIndex.cpp
    src/core/SearchEngine.cpp
)
target_include_directories(inkwell_core PUBLIC src)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
qt_add_executable(inkwell src/main.cpp)
target_link_libraries(inkwell PRIVATE inkwell_core Qt6::Widgets)

# ---------------------------------------------------------------------------
# Tests -- one executable per unit, registered with CTest
# ---------------------------------------------------------------------------
enable_testing()
foreach(unit tokenizer invertedindex searchengine)
    add_executable(tst_${unit} tests/tst_${unit}.cpp)
    target_link_libraries(tst_${unit} PRIVATE inkwell_core Qt6::Test)
    add_test(NAME ${unit} COMMAND tst_${unit})
endforeach()
