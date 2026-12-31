#include <type_traits>
#include <vector>

#include "test.hpp"
#include "mindstack/core/version.hpp"
#include "mindstack/core/utils/path.hpp"
#include "mindstack/core/utils/string.hpp"
#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"

namespace
{

struct noncopyable_probe : mindstack::noncopyable
{
};

static_assert(!std::is_copy_constructible<noncopyable_probe>::value,
    "noncopyable must disable copy construction");

static_assert(!std::is_copy_assignable<noncopyable_probe>::value,
    "noncopyable must disable copy assignment");

}

TEST_CASE(utils_version)
{
    TEST_ASSERT_EQ(mindstack::version_major(), MINDSTACK_VERSION_MAJOR);
    TEST_ASSERT_EQ(mindstack::version_minor(), MINDSTACK_VERSION_MINOR);
    TEST_ASSERT_EQ(mindstack::version_patch(), MINDSTACK_VERSION_PATCH);
    TEST_ASSERT_EQ(std::string(mindstack::version()),
        std::string(MINDSTACK_VERSION_STRING));
}

TEST_CASE(utils_string)
{
    TEST_ASSERT_EQ(mindstack::utils::trim("  hello  "), std::string("hello"));
    TEST_ASSERT_EQ(mindstack::utils::trim("\thello\t"), std::string("hello"));
    TEST_ASSERT_EQ(mindstack::utils::trim("   "), std::string(""));
    TEST_ASSERT_EQ(mindstack::utils::trim(""), std::string(""));
    TEST_ASSERT_EQ(mindstack::utils::trim("a b"), std::string("a b"));

    TEST_ASSERT_EQ(mindstack::utils::lowercase("HeLLo 123!"),
        std::string("hello 123!"));
    TEST_ASSERT_EQ(mindstack::utils::lowercase(""), std::string(""));

    TEST_ASSERT(mindstack::utils::equals_ignore_case("AbC", "aBc"));
    TEST_ASSERT(mindstack::utils::equals_ignore_case("", ""));
    TEST_ASSERT(!mindstack::utils::equals_ignore_case("abc", "abcd"));
    TEST_ASSERT(!mindstack::utils::equals_ignore_case("abc", "abd"));
}

TEST_CASE(utils_path)
{
    TEST_ASSERT_EQ(mindstack::utils::parent_path(""),
        std::string());
    TEST_ASSERT_EQ(mindstack::utils::parent_path("abc"),
        std::string());
    TEST_ASSERT_EQ(mindstack::utils::parent_path("/abc"),
        std::string("/"));
    TEST_ASSERT_EQ(mindstack::utils::parent_path("/a/b"),
        std::string("/a"));
    TEST_ASSERT_EQ(mindstack::utils::parent_path("a/b/c"),
        std::string("a/b"));

    TEST_ASSERT(mindstack::utils::is_readable(
        mindstack::test::source_path("config/config.default.json")));
    TEST_ASSERT(!mindstack::utils::is_readable(
        mindstack::test::temp_path("missing_file_for_readable_test")));

    TEST_ASSERT(!mindstack::utils::current_work_dir().empty());
    TEST_ASSERT(!mindstack::utils::executable_dir().empty());

    std::string root = MINDSTACK_SOURCE_DIR;
    TEST_ASSERT_EQ(mindstack::utils::find_project_root(root, "/nonexistent"),
        root);
    TEST_ASSERT_EQ(mindstack::utils::find_project_root(
        "/nonexistent_dir", root), root);
    TEST_ASSERT_EQ(mindstack::utils::find_project_root(
        "/nonexistent_dir", "/nonexistent_exe"), std::string());

    TEST_ASSERT_EQ(mindstack::utils::normalize_path(""),
        std::string("/"));
    TEST_ASSERT_EQ(mindstack::utils::normalize_path("/"),
        std::string("/"));
    TEST_ASSERT_EQ(mindstack::utils::normalize_path("/a/b/"),
        std::string("/a/b"));
    TEST_ASSERT_EQ(mindstack::utils::normalize_path("/a//b///"),
        std::string("/a//b"));

    TEST_ASSERT(!mindstack::utils::is_safe_relative_path(""));
    TEST_ASSERT(!mindstack::utils::is_safe_relative_path("/a"));
    TEST_ASSERT(mindstack::utils::is_safe_relative_path("a/b"));
    TEST_ASSERT(mindstack::utils::is_safe_relative_path("a..b"));
    TEST_ASSERT(!mindstack::utils::is_safe_relative_path("../a"));
    TEST_ASSERT(!mindstack::utils::is_safe_relative_path("a/../b"));
    TEST_ASSERT(!mindstack::utils::is_safe_relative_path(".."));

    std::vector<std::string> parts;
    parts.push_back("old");
    mindstack::utils::split_path("/a/b//c/", parts);
    TEST_ASSERT_EQ(parts.size(), std::size_t(3));
    TEST_ASSERT_EQ(parts[0], std::string("a"));
    TEST_ASSERT_EQ(parts[1], std::string("b"));
    TEST_ASSERT_EQ(parts[2], std::string("c"));

    mindstack::utils::split_path("", parts);
    TEST_ASSERT(parts.empty());
}

TEST_CASE(utils_json)
{
    mindstack::json_type value;
    TEST_ASSERT(mindstack::json_cast("{\"a\":1}", value));
    TEST_ASSERT(value.is_object());
    TEST_ASSERT_EQ(value["a"].get<int>(), 1);

    TEST_ASSERT(!mindstack::json_cast("{", value));

    std::string config_path =
        mindstack::test::source_path("config/config.default.json");
    mindstack::json_type config;
    TEST_ASSERT(mindstack::read_json_file(config_path, config));
    TEST_ASSERT(config.contains("log"));

    mindstack::json_type missing;
    TEST_ASSERT(!mindstack::read_json_file(
        mindstack::test::temp_path("no_such_json_file"), missing));

    mindstack::json_type dst = mindstack::test::json_parse(
        "{\"a\":{\"x\":1,\"y\":2},\"b\":1}");
    mindstack::json_type src = mindstack::test::json_parse(
        "{\"a\":{\"y\":3,\"z\":4},\"b\":2}");
    mindstack::merge_json(dst, src);
    TEST_ASSERT_EQ(dst["a"]["x"].get<int>(), 1);
    TEST_ASSERT_EQ(dst["a"]["y"].get<int>(), 3);
    TEST_ASSERT_EQ(dst["a"]["z"].get<int>(), 4);
    TEST_ASSERT_EQ(dst["b"].get<int>(), 2);

    mindstack::json_type replace_dst = mindstack::test::json_parse("{\"a\":1}");
    mindstack::merge_json(replace_dst, mindstack::json_type(2));
    TEST_ASSERT(replace_dst.is_number());
    TEST_ASSERT_EQ(replace_dst.get<int>(), 2);

    mindstack::json_type object_dst = mindstack::test::json_parse("{\"a\":1}");
    mindstack::merge_json_object(object_dst,
        mindstack::test::json_parse("{\"b\":2}"));
    TEST_ASSERT_EQ(object_dst["a"].get<int>(), 1);
    TEST_ASSERT_EQ(object_dst["b"].get<int>(), 2);
    mindstack::merge_json_object(object_dst, mindstack::json_type(1));
    TEST_ASSERT_EQ(object_dst["a"].get<int>(), 1);

    mindstack::json_type cfg = mindstack::test::json_parse(
        "{\"obj\":{\"k\":1},\"arr\":[1,2,3],\"num\":2}");
    TEST_ASSERT_EQ(mindstack::get_json_object(cfg, "obj")["k"].get<int>(), 1);
    TEST_ASSERT(mindstack::get_json_object(cfg, "missing").is_object());
    TEST_ASSERT(mindstack::get_json_object(cfg, "arr").is_object());
    TEST_ASSERT_EQ(mindstack::get_json_array_size(cfg, "arr"),
        std::size_t(3));
    TEST_ASSERT_EQ(mindstack::get_json_array_size(cfg, "obj"),
        std::size_t(0));
    TEST_ASSERT_EQ(mindstack::get_json_array_size(cfg, "missing"),
        std::size_t(0));
}
