cmake_minimum_required(VERSION 3.16)

project(mindstack LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(MINDSTACK_DEPS_DIR "${CMAKE_CURRENT_SOURCE_DIR}/deps/packages"
    CACHE PATH "Directory holding dependencies installed by deps/deps_install.py")

if(NOT EXISTS "${MINDSTACK_DEPS_DIR}")
    message(FATAL_ERROR
        "Dependencies not found in: ${MINDSTACK_DEPS_DIR}\n"
        "Run: cd deps && python3 deps_install.py")
endif()

list(APPEND CMAKE_PREFIX_PATH "${MINDSTACK_DEPS_DIR}")

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)
find_package(lcy REQUIRED)
find_package(spdlog REQUIRED)
find_package(uriparser REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(nlohmann_json_schema_validator REQUIRED)
find_package(CURL REQUIRED)

add_library(mindstack_core INTERFACE)
add_library(mindstack::core ALIAS mindstack_core)

set(MINDSTACK_GENERATED_INCLUDE_DIR "${CMAKE_BINARY_DIR}/include")
set(MINDSTACK_INCLUDE_LINK "${MINDSTACK_GENERATED_INCLUDE_DIR}/mindstack")

file(MAKE_DIRECTORY "${MINDSTACK_GENERATED_INCLUDE_DIR}")
if(NOT EXISTS "${MINDSTACK_INCLUDE_LINK}" AND NOT IS_SYMLINK "${MINDSTACK_INCLUDE_LINK}")
    file(CREATE_LINK "${CMAKE_CURRENT_SOURCE_DIR}" "${MINDSTACK_INCLUDE_LINK}" SYMBOLIC)
endif()

set(MINDSTACK_APP_GENERATED_INCLUDE_DIR "${CMAKE_BINARY_DIR}/generated/include")
set(MINDSTACK_APP_ALL_HEADER "${MINDSTACK_APP_GENERATED_INCLUDE_DIR}/mindstack/app/all.hpp")

file(MAKE_DIRECTORY "${MINDSTACK_APP_GENERATED_INCLUDE_DIR}/mindstack/app")
file(GLOB_RECURSE MINDSTACK_APP_HEADERS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/app/*.hpp")
list(SORT MINDSTACK_APP_HEADERS)
file(WRITE "${MINDSTACK_APP_ALL_HEADER}"
    "#ifndef _MINDSTACK_APP_ALL_HPP_\n#define _MINDSTACK_APP_ALL_HPP_\n\n")
foreach(mindstack_app_header IN LISTS MINDSTACK_APP_HEADERS)
    file(RELATIVE_PATH mindstack_app_rel
        "${CMAKE_CURRENT_SOURCE_DIR}" "${mindstack_app_header}")
    file(APPEND "${MINDSTACK_APP_ALL_HEADER}"
        "#include \"mindstack/${mindstack_app_rel}\"\n")
endforeach()
file(APPEND "${MINDSTACK_APP_ALL_HEADER}" "\n#endif  // _MINDSTACK_APP_ALL_HPP_\n")

target_include_directories(mindstack_core INTERFACE
    $<BUILD_INTERFACE:${MINDSTACK_GENERATED_INCLUDE_DIR}>
    $<BUILD_INTERFACE:${MINDSTACK_APP_GENERATED_INCLUDE_DIR}>
    $<BUILD_INTERFACE:${MINDSTACK_DEPS_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/deps/sources/mustache>
)

if(NOT MSVC)
    target_link_options(mindstack_core INTERFACE
        "-Wl,-rpath,${MINDSTACK_DEPS_DIR}/lib"
    )
endif()

target_link_libraries(mindstack_core INTERFACE
    lcy::lcy
    spdlog::spdlog
    uriparser::uriparser
    nlohmann_json::nlohmann_json
    nlohmann_json_schema_validator::validator
    CURL::libcurl
    Threads::Threads
)

add_executable(mindstack
    main.cc
)
target_link_libraries(mindstack PRIVATE mindstack_core)

if(MSVC)
    target_compile_options(mindstack PRIVATE /W4)
else()
    target_compile_options(mindstack PRIVATE -Wall -Wextra)
endif()
