add_executable(log_coverage_test coverage/core/log.cc)
target_link_libraries(log_coverage_test PRIVATE mindstack_core)

add_executable(log_smoke_test smoke/core/log.cc)
target_link_libraries(log_smoke_test PRIVATE mindstack_core)

add_executable(web_smoke_test smoke/core/web.cc)
target_link_libraries(web_smoke_test PRIVATE mindstack_core)

if(MSVC)
    target_compile_options(log_coverage_test PRIVATE /W4)
    target_compile_options(log_smoke_test PRIVATE /W4)
    target_compile_options(web_smoke_test PRIVATE /W4)
else()
    target_compile_options(log_coverage_test PRIVATE -Wall -Wextra)
    target_compile_options(log_smoke_test PRIVATE -Wall -Wextra)
    target_compile_options(web_smoke_test PRIVATE -Wall -Wextra)
endif()

add_test(NAME log_coverage_test COMMAND log_coverage_test)
add_test(NAME log_smoke_test COMMAND log_smoke_test)
add_test(NAME web_smoke_test COMMAND web_smoke_test)
