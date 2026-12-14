cmake_minimum_required(VERSION 3.20)
project(vocabulary_trainer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Engine + Storage: logic and file access without console output (used by app and tests).
add_library(trainer_core STATIC
        src/Engine/AnswerCheck.cpp
        src/Engine/Collisions.cpp
        src/Engine/GapQuiz.cpp
        src/Engine/GapText.cpp
        src/Engine/Grammar.cpp
        src/Engine/GrammarQuiz.cpp
        src/Engine/Leitner.cpp
        src/Engine/LevelChain.cpp
        src/Engine/LevelProgress.cpp
        src/Engine/LevelRound.cpp
        src/Engine/LevelNavigation.cpp
        src/Engine/MyWords.cpp
        src/Engine/Progress.cpp
        src/Engine/StudyItem.cpp
        src/Engine/Utf8Text.cpp
        src/Storage/GapSentenceFiles.cpp
        src/Storage/GrammarFiles.cpp
        src/Storage/LanguageProfileFile.cpp
        src/Storage/LevelChainLoader.cpp
        src/Storage/LevelStore.cpp
        src/Storage/MyWordsFile.cpp
        src/Storage/MyWordsStore.cpp
        src/Storage/ProgressFile.cpp
        src/Storage/TsvFile.cpp
        src/Storage/UnlockFile.cpp
        src/Storage/WordListFiles.cpp)
target_include_directories(trainer_core PUBLIC src)

# Stream-based console input and dialogs (testable without a terminal).
add_library(console_io STATIC
        src/Presentation/ConsoleInput.cpp
        src/Presentation/GapQuizDialog.cpp
        src/Presentation/GrammarMenu.cpp
        src/Presentation/GrammarQuizDialog.cpp
        src/Presentation/Navigation.cpp
        src/Presentation/MyWordsDialogs.cpp
        src/Presentation/MyWordsMenu.cpp
        src/Presentation/LevelMenu.cpp
        src/Presentation/App.cpp
        src/Presentation/StudyQuiz.cpp)
target_link_libraries(console_io PUBLIC trainer_core)

add_executable(vocabulary_trainer
        main.cpp)
target_link_libraries(vocabulary_trainer PRIVATE trainer_core console_io)
# Default project folder (holds data/, user/ and progress/); can be overridden by the first argument.
target_compile_definitions(vocabulary_trainer PRIVATE VT_DEFAULT_ROOT="${CMAKE_SOURCE_DIR}")

enable_testing()
add_subdirectory(tests)
