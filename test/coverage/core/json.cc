#include <cstdio>
#include <string>
#include <fstream>
#include <iostream>
#include <unistd.h>

#include "mindstack/core/json.hpp"
#include "mindstack/core/util/json.hpp"

using mindstack::json_type;

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        ++g_checks;                                                     \
        if ( !(cond) ) {                                                \
            ++g_failures;                                               \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__       \
                      << ": " #cond << std::endl;                       \
        }                                                               \
    } while ( 0 )

template <
    typename Expected,
    typename Actual
>
static void check_eq(const char* file,
    int line, const char* expected_expr,
    const char* actual_expr, const Expected& expected,
    const Actual& actual)
{
    ++g_checks;
    if ( !(expected == actual) ) {
        ++g_failures;
        std::cerr << "FAILED " << file << ":" << line << ": "
                  << expected_expr << " == " << actual_expr << std::endl
                  << "  expected: " << expected << std::endl
                  << "  actual  : " << actual << std::endl;
    }
}

#define CHECK_EQ(expected, actual) \
    check_eq(__FILE__, __LINE__, #expected, #actual, (expected), (actual))

static void run_test(const char* name, void (*test)())
{
    int checks_before = g_checks;
    int failures_before = g_failures;

    std::cout << "[ RUN  ] " << name << std::endl << std::flush;
    test();

    int checks = g_checks - checks_before;
    int failures = g_failures - failures_before;

    if ( failures == 0 ) {
        std::cout << "[  OK  ] " << name << " (" << checks << " checks)"
                  << std::endl;
    } else {
        std::cout << "[ FAIL ] " << name << " ("
                  << failures << " of " << checks << " checks failed)"
                  << std::endl;
    }
}

static std::string test_path(const std::string& name)
{
    return "/tmp/mindstack_json_test_" + std::to_string(::getpid())
        + "_" + name;
}

static void test_merge_json()
{
    json_type dst = json_type::parse(
        R"({"a":{"b":1},"c":1,"arr":[1,2]})");
    json_type src = json_type::parse(
        R"({"a":{"d":2},"c":3,"arr":[3],"e":4})");

    mindstack::util::merge_json(dst, src);

    CHECK_EQ(1, dst["a"]["b"].get<int>());
    CHECK_EQ(2, dst["a"]["d"].get<int>());
    CHECK_EQ(3, dst["c"].get<int>());
    CHECK_EQ(4, dst["e"].get<int>());
    CHECK_EQ(static_cast<std::size_t>(1), dst["arr"].size());
    CHECK_EQ(3, dst["arr"][0].get<int>());

    json_type replaced = json_type::parse(R"({"a":1})");
    mindstack::util::merge_json(replaced, json_type::array({1, 2}));
    CHECK(replaced.is_array());
    CHECK_EQ(static_cast<std::size_t>(2), replaced.size());

    json_type replaced_dst = json_type::array({1});
    mindstack::util::merge_json(
        replaced_dst, json_type::parse(R"({"x":1})"));
    CHECK(replaced_dst.is_object());
    CHECK_EQ(1, replaced_dst["x"].get<int>());

    json_type untouched = json_type::parse(R"({"k":"v"})");
    mindstack::util::merge_json(untouched, json_type::object());
    CHECK_EQ(std::string("v"), untouched["k"].get<std::string>());
}

static void test_load_json_file()
{
    std::string path = test_path("config.json");

    {
        std::ofstream out(path.c_str());
        out << R"({"x":42,"name":"value"})";
    }

    json_type parsed;
    CHECK(mindstack::util::load_json_file(path, parsed));
    CHECK_EQ(42, parsed["x"].get<int>());
    CHECK_EQ(std::string("value"), parsed["name"].get<std::string>());

    json_type missing;
    CHECK(!mindstack::util::load_json_file(
        test_path("does_not_exist.json"), missing));

    {
        std::ofstream out(test_path("empty.json").c_str());
    }

    json_type empty;
    CHECK(!mindstack::util::load_json_file(test_path("empty.json"), empty));

    {
        std::ofstream out(test_path("blank.json").c_str());
        out << "  \n\t  \n";
    }

    json_type blank;
    CHECK(!mindstack::util::load_json_file(test_path("blank.json"), blank));

    std::remove(path.c_str());
    std::remove(test_path("empty.json").c_str());
    std::remove(test_path("blank.json").c_str());
}

static void test_json_cast()
{
    json_type out = json_type::parse("1");

    CHECK(mindstack::util::json_cast(R"({"a":1})", out));
    CHECK(out.is_object());
    CHECK_EQ(1, out["a"].get<int>());

    CHECK(mindstack::util::json_cast("[1,2,3]", out));
    CHECK(out.is_array());
    CHECK_EQ(static_cast<std::size_t>(3), out.size());

    CHECK(mindstack::util::json_cast(R"("text")", out));
    CHECK_EQ(std::string("text"), out.get<std::string>());

    CHECK(mindstack::util::json_cast("42", out));
    CHECK_EQ(42, out.get<int>());

    CHECK(mindstack::util::json_cast("true", out));
    CHECK_EQ(true, out.get<bool>());

    CHECK(!mindstack::util::json_cast("{", out));
    CHECK(out.is_null());

    CHECK(!mindstack::util::json_cast("", out));
    CHECK(out.is_null());

    CHECK(!mindstack::util::json_cast("{}{}", out));
    CHECK(out.is_null());

    CHECK(!mindstack::util::json_cast("not json", out));
    CHECK(out.is_null());
}

static void test_json_literal()
{
    json_type value = R"({"name":"mindstack","count":2})"_json;

    CHECK(value.is_object());
    CHECK_EQ(std::string("mindstack"), value["name"].get<std::string>());
    CHECK_EQ(2, value["count"].get<int>());
}

int main()
{
    run_test("merge_json", test_merge_json);
    run_test("load_json_file", test_load_json_file);
    run_test("json_cast", test_json_cast);
    run_test("json_literal", test_json_literal);

    if ( g_failures != 0 ) {
        std::cerr << g_failures << " of " << g_checks
                  << " checks failed" << std::endl;
        return 1;
    }

    std::cout << "all " << g_checks << " checks passed" << std::endl;
    return 0;
}
