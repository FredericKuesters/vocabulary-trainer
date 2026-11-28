cmake_minimum_required(VERSION 3.20)
project(vocabulary_trainer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Engine + Storage: logic and file access without console output (used by app and tests).
add_library(trainer_core STATIC
        src/Engine/Leitner.cpp
        src/Storage/LegacyCardFile.cpp)
target_include_directories(trainer_core PUBLIC src)

# Console input helpers (stream based, testable without a terminal).
add_library(console_input STATIC
        src/Presentation/ConsoleInput.cpp)
target_link_libraries(console_input PUBLIC trainer_core)

add_executable(vocabulary_trainer
        main.cpp
        src/Presentation/ConsoleUI.cpp)
target_link_libraries(vocabulary_trainer PRIVATE trainer_core console_input)

enable_testing()
add_subdirectory(tests)
