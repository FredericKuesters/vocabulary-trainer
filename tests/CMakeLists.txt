# Each test is a small executable that returns 0 on success.
# Register new tests with add_unit_test(<name> <source>).
function(add_unit_test name source)
    add_executable(${name} ${source})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    target_link_libraries(${name} PRIVATE trainer_core)
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_unit_test(test_harness test_harness.cpp)
add_unit_test(test_leitner test_leitner.cpp)
add_unit_test(test_legacy_card_file test_legacy_card_file.cpp)
