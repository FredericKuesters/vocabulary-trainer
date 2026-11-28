cmake_minimum_required(VERSION 3.20)
project(Vokabel_Trainer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Engine + Storage: logic and file access without console output (used by app and tests).
add_library(trainer_core STATIC
        src/Engine/Leitner.cpp
        src/Storage/VokabelDatei.cpp)
target_include_directories(trainer_core PUBLIC src)

add_executable(Vokabel_Trainer
        main.cpp
        src/Presentation/KonsolenUI.cpp)
target_link_libraries(Vokabel_Trainer PRIVATE trainer_core)

enable_testing()
add_subdirectory(tests)
