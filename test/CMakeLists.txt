add_executable(log_coverage_test coverage/core/log.cc)
add_executable(json_coverage_test coverage/core/json.cc)
add_executable(web_coverage_test coverage/core/web.cc)
add_executable(schedule_coverage_test coverage/core/schedule.cc)

add_executable(log_smoke_test smoke/core/log.cc)
add_executable(web_smoke_test smoke/core/web.cc)
add_executable(schedule_smoke_test smoke/core/schedule.cc)
add_executable(network_smoke_test smoke/core/network.cc)
add_executable(app_smoke_test smoke/core/app.cc)

set(MINDSTACK_TEST_TARGETS
    log_coverage_test
    json_coverage_test
    web_coverage_test
    schedule_coverage_test
    log_smoke_test
    web_smoke_test
    schedule_smoke_test
    network_smoke_test
    app_smoke_test
)

foreach(target ${MINDSTACK_TEST_TARGETS})
    target_link_libraries(${target} PRIVATE mindstack_core)

    if(MSVC)
        target_compile_options(${target} PRIVATE /W4)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra)
    endif()
endforeach()

add_test(NAME log_coverage_test COMMAND log_coverage_test)
add_test(NAME json_coverage_test COMMAND json_coverage_test)
add_test(NAME web_coverage_test COMMAND web_coverage_test)
add_test(NAME schedule_coverage_test COMMAND schedule_coverage_test)
add_test(NAME log_smoke_test COMMAND log_smoke_test)
add_test(NAME web_smoke_test COMMAND web_smoke_test)
add_test(NAME schedule_smoke_test COMMAND schedule_smoke_test)
add_test(NAME network_smoke_test COMMAND network_smoke_test)
add_test(NAME app_smoke_test COMMAND app_smoke_test)

# app components resolve their static/view paths relative to the project root.
set_tests_properties(app_smoke_test PROPERTIES
    WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
