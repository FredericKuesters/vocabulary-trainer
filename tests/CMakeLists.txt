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
add_unit_test(test_gap_text test_gap_text.cpp)
add_unit_test(test_gap_quiz test_gap_quiz.cpp)
add_unit_test(test_progress test_progress.cpp)
add_unit_test(test_collisions test_collisions.cpp)
add_unit_test(test_level_progress test_level_progress.cpp)
add_unit_test(test_level_storage test_level_storage.cpp)
add_unit_test(test_level_round test_level_round.cpp)
add_unit_test(test_level_navigation test_level_navigation.cpp)
add_unit_test(test_my_words_and_study_items test_my_words_and_study_items.cpp)
add_unit_test(test_tsv_file test_tsv_file.cpp)
add_unit_test(test_word_list_files test_word_list_files.cpp)
add_unit_test(test_language_profiles test_language_profiles.cpp)
add_unit_test(test_user_files test_user_files.cpp)
add_unit_test(test_my_words_store test_my_words_store.cpp)
add_unit_test(test_console_input test_console_input.cpp console_io)
add_unit_test(test_navigation test_navigation.cpp console_io)
add_unit_test(test_study_dialogs test_study_dialogs.cpp console_io)
add_unit_test(test_gap_dialog test_gap_dialog.cpp console_io)
add_unit_test(test_app_session test_app_session.cpp console_io)
add_unit_test(test_invented_language test_invented_language.cpp console_io)
add_unit_test(test_level_session test_level_session.cpp console_io)

# Python data validator: its own unit tests and a run over the real data/ folder.
find_package(Python3 COMPONENTS Interpreter)
if (Python3_Interpreter_FOUND)
    add_test(NAME validate_data_unittests
             COMMAND ${Python3_EXECUTABLE} -B -m unittest discover -s ${CMAKE_SOURCE_DIR}/tools/tests)
    add_test(NAME validate_data
             COMMAND ${Python3_EXECUTABLE} -B ${CMAKE_SOURCE_DIR}/tools/validate_data.py ${CMAKE_SOURCE_DIR}/data)
    set_tests_properties(validate_data_unittests validate_data PROPERTIES TIMEOUT 60)
else ()
    message(WARNING "Python 3 not found: data validator tests are skipped")
endif ()
