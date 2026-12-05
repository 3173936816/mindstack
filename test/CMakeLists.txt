add_executable(log_test core/log.cc)
target_link_libraries(log_test PRIVATE mindstack_core)

if(MSVC)
    target_compile_options(log_test PRIVATE /W4)
else()
    target_compile_options(log_test PRIVATE -Wall -Wextra)
endif()

add_test(NAME log_test COMMAND log_test)
