# Each test is a small executable that returns 0 on success.
# Register new tests with add_unit_test(<name> <source> [extra libraries...]).
# Every test gets a timeout so a hanging test fails instead of blocking the run.
function(add_unit_test name source)
    add_executable(${name} ${source})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(${name} PRIVATE trainer_core ${ARGN})
    target_compile_definitions(${name} PRIVATE VT_FIXTURE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures"
                                               VT_DATA_DIR="${CMAKE_SOURCE_DIR}/data")
    add_test(NAME ${name} COMMAND ${name})
    set_tests_properties(${name} PROPERTIES TIMEOUT 10)
endfunction()

add_unit_test(test_harness test_harness.cpp)
add_unit_test(test_leitner test_leitner.cpp)
add_unit_test(test_answer_check test_answer_check.cpp)
add_unit_test(test_progress test_progress.cpp)
add_unit_test(test_my_words_and_study_items test_my_words_and_study_items.cpp)
add_unit_test(test_tsv_file test_tsv_file.cpp)
add_unit_test(test_word_list_files test_word_list_files.cpp)
add_unit_test(test_language_profiles test_language_profiles.cpp)
add_unit_test(test_user_files test_user_files.cpp)
add_unit_test(test_my_words_store test_my_words_store.cpp)
add_unit_test(test_console_input test_console_input.cpp console_io)
add_unit_test(test_study_dialogs test_study_dialogs.cpp console_io)
add_unit_test(test_app_session test_app_session.cpp console_io)
add_unit_test(test_invented_language test_invented_language.cpp console_io)
