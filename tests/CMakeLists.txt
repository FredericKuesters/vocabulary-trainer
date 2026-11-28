# Each test is a small executable that returns 0 on success.
# Register new tests with add_unit_test(<name> <source>).
function(add_unit_test name source)
    add_executable(${name} ${source})
    target_include_directories(${name} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_unit_test(test_harness test_harness.cpp)
