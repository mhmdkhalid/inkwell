cmake_minimum_required(VERSION 3.21)
project(inkwell VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql Test)
qt_standard_project_setup()

# ---------------------------------------------------------------------------
# inkwell_core -- pure C++, deliberately NO Qt dependency.
#
# Holds the search logic and the NoteRepository interface. Keeping Qt out is
# what makes this unit-testable without a GUI, and keeps the dependency
# direction one-way: storage and ui depend on core, never the reverse.
# ---------------------------------------------------------------------------
add_library(inkwell_core STATIC
    src/core/Tokenizer.cpp
    src/core/InvertedIndex.cpp
    src/core/SearchEngine.cpp
    src/core/NoteService.cpp
)
target_include_directories(inkwell_core PUBLIC src)

# ---------------------------------------------------------------------------
# inkwell_storage -- the SQLite implementation of NoteRepository.
# The only part of the project that links Qt6::Sql.
# ---------------------------------------------------------------------------
add_library(inkwell_storage STATIC
    src/storage/SqliteNoteRepository.cpp
)
target_link_libraries(inkwell_storage PUBLIC inkwell_core Qt6::Sql)

# ---------------------------------------------------------------------------
# Application
# ---------------------------------------------------------------------------
qt_add_executable(inkwell src/main.cpp)
target_link_libraries(inkwell PRIVATE inkwell_storage Qt6::Widgets)

# ---------------------------------------------------------------------------
# Tests -- one executable per unit, registered with CTest
# ---------------------------------------------------------------------------
enable_testing()

function(inkwell_add_test name link_target)
    add_executable(tst_${name} tests/tst_${name}.cpp)
    target_link_libraries(tst_${name} PRIVATE ${link_target} Qt6::Test)
    add_test(NAME ${name} COMMAND tst_${name})
endfunction()

# These link core only -- proof that the code under test needs no Qt.
inkwell_add_test(tokenizer      inkwell_core)
inkwell_add_test(invertedindex  inkwell_core)
inkwell_add_test(searchengine   inkwell_core)
inkwell_add_test(noteservice    inkwell_core)

inkwell_add_test(sqliterepository inkwell_storage)
