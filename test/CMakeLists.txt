add_executable(log_coverage_test coverage/core/log.cc)
target_link_libraries(log_coverage_test PRIVATE mindstack_core)

add_executable(log_self_test self/core/log.cc)
target_link_libraries(log_self_test PRIVATE mindstack_core)

if(MSVC)
    target_compile_options(log_coverage_test PRIVATE /W4)
    target_compile_options(log_self_test PRIVATE /W4)
else()
    target_compile_options(log_coverage_test PRIVATE -Wall -Wextra)
    target_compile_options(log_self_test PRIVATE -Wall -Wextra)
endif()

add_test(NAME log_coverage_test COMMAND log_coverage_test)
add_test(NAME log_self_test COMMAND log_self_test)
