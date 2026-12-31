add_executable(mindstack_test
    main.cc
    test_utils.cc
    test_http.cc
    test_log.cc
    test_worker.cc
    test_schedule.cc
    test_web.cc
    test_init.cc
    test_network.cc
    test_db_mysql.cc
    test_db_redis.cc
)

target_link_libraries(mindstack_test PRIVATE mindstack_core)

target_compile_definitions(mindstack_test PRIVATE
    MINDSTACK_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
)

if(MSVC)
    target_compile_options(mindstack_test PRIVATE /W4)
else()
    target_compile_options(mindstack_test PRIVATE -Wall -Wextra)
endif()

add_test(NAME mindstack_test COMMAND mindstack_test)
set_tests_properties(mindstack_test PROPERTIES
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
)
