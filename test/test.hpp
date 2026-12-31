#ifndef _MINDSTACK_TEST_TEST_HPP_
#define _MINDSTACK_TEST_TEST_HPP_

#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <iostream>
#include <unistd.h>
#include <sys/stat.h>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace test
{

struct test_case
{
    const char* name;
    void (*func)();
};

inline std::vector<test_case>& cases()
{
    static std::vector<test_case> list;
    return list;
}

inline int& failure_count()
{
    static int count = 0;
    return count;
}

struct registrar
{
    registrar(const char* name, void (*func)())
    {
        test_case item;
        item.name = name;
        item.func = func;
        cases().push_back(item);
    }
};

inline void report_failure(const char* file, int line,
    const std::string& message)
{
    ++failure_count();
    std::cerr << file << ":" << line << ": " << message << std::endl;
}

inline std::string temp_dir()
{
    static std::string dir;

    if ( dir.empty() ) {
        char pattern[] = "/tmp/mindstack_test_XXXXXX";
        char* result = ::mkdtemp(pattern);

        if ( result == 0 ) {
            dir = "/tmp";
        } else {
            dir = result;
        }
    }

    return dir;
}

inline std::string temp_path(const std::string& name)
{
    return temp_dir() + "/" + name;
}

inline bool write_text_file(const std::string& path,
    const std::string& content)
{
    std::ofstream stream(path.c_str(), std::ios::binary);

    if ( !stream ) {
        return false;
    }

    stream.write(content.data(), static_cast<std::streamsize>(content.size()));
    return stream.good();
}

inline std::string read_text_file(const std::string& path)
{
    std::ifstream stream(path.c_str(), std::ios::binary);

    if ( !stream ) {
        return std::string();
    }

    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return buffer.str();
}

inline mindstack::json_type json_parse(const std::string& text)
{
    return mindstack::json_type::parse(text);
}

inline std::string source_path(const std::string& relative)
{
    return std::string(MINDSTACK_SOURCE_DIR) + "/" + relative;
}

}   // namespace test
}   // namespace mindstack

#define TEST_CASE(name)                                                        \
    static void test_##name();                                                 \
    static ::mindstack::test::registrar test_registrar_##name(                 \
        #name, &test_##name);                                                  \
    static void test_##name()

#define TEST_ASSERT(condition)                                                 \
    do {                                                                       \
        if ( !(condition) ) {                                                  \
            ::mindstack::test::report_failure(__FILE__, __LINE__,              \
                std::string("assert failed: ") + #condition);                  \
        }                                                                      \
    } while ( 0 )

#define TEST_ASSERT_EQ(actual, expected)                                       \
    do {                                                                       \
        const auto& test_actual = (actual);                                    \
        const auto& test_expected = (expected);                                \
        if ( !(test_actual == test_expected) ) {                               \
            std::ostringstream test_oss;                                       \
            test_oss << "assert failed: " << #actual << " == " << #expected    \
                << ", got [" << test_actual << "] vs [" << test_expected       \
                << "]";                                                        \
            ::mindstack::test::report_failure(__FILE__, __LINE__,              \
                test_oss.str());                                               \
        }                                                                      \
    } while ( 0 )

#define TEST_ASSERT_THROW(statements, exception_type)                          \
    do {                                                                       \
        bool test_thrown = false;                                              \
        try {                                                                  \
            statements;                                                        \
        } catch ( const exception_type& ) {                                    \
            test_thrown = true;                                                \
        } catch ( ... ) {                                                      \
        }                                                                      \
        if ( !test_thrown ) {                                                  \
            ::mindstack::test::report_failure(__FILE__, __LINE__,              \
                std::string("expected exception ") + #exception_type           \
                + " from: " + #statements);                                    \
        }                                                                      \
    } while ( 0 )

#define TEST_ASSERT_NO_THROW(statements)                                       \
    do {                                                                       \
        try {                                                                  \
            statements;                                                        \
        } catch ( const std::exception& test_exception ) {                     \
            ::mindstack::test::report_failure(__FILE__, __LINE__,              \
                std::string("unexpected exception: ")                          \
                + test_exception.what());                                      \
        } catch ( ... ) {                                                      \
            ::mindstack::test::report_failure(__FILE__, __LINE__,              \
                "unexpected exception");                                       \
        }                                                                      \
    } while ( 0 )

#endif  // _MINDSTACK_TEST_TEST_HPP_
