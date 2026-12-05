#include <cstddef>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "mindstack/core/log/detail/console_sink.hpp"
#include "mindstack/core/log/detail/logger.hpp"
#include "mindstack/core/log/detail/rotating_file_sink.hpp"

using namespace mindstack::core::log::detail;

// ---------------------------------------------------------------------------
// Minimal test harness
// ---------------------------------------------------------------------------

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

template <typename Expected, typename Actual>
static void check_eq(const char* file, int line,
    const char* expected_expr, const char* actual_expr,
    const Expected& expected, const Actual& actual)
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

#define CHECK_THROW(expr, extype)                                       \
    do {                                                                \
        ++g_checks;                                                     \
        bool caught_ = false;                                           \
        try {                                                           \
            expr;                                                       \
        } catch ( const extype& ) {                                     \
            caught_ = true;                                             \
        } catch ( ... ) {                                               \
        }                                                               \
        if ( !caught_ ) {                                               \
            ++g_failures;                                               \
            std::cerr << "FAILED " << __FILE__ << ":" << __LINE__       \
                      << ": expected " #extype " from " #expr          \
                      << std::endl;                                     \
        }                                                               \
    } while ( 0 )

static event::sptr_type make_event(level lv, const std::string& file,
    std::size_t line, const std::string& logger_name,
    const std::string& message)
{
    event::sptr_type esptr =
        std::make_shared<event>(lv, file, line, logger_name);
    esptr->get_oss() << message;
    return esptr;
}

static std::string strftime_of(std::time_t timestamp, const std::string& fmt)
{
    struct tm tm_value;
    ::localtime_r(&timestamp, &tm_value);

    char buffer[256];
    std::size_t size =
        ::strftime(buffer, sizeof(buffer), fmt.c_str(), &tm_value);
    return std::string(buffer, size);
}

// ---------------------------------------------------------------------------
// level
// ---------------------------------------------------------------------------

static void test_level()
{
    CHECK_EQ(std::string("TRACE"), level_to_string(level::trace));
    CHECK_EQ(std::string("DEBUG"), level_to_string(level::debug));
    CHECK_EQ(std::string("INFO"), level_to_string(level::info));
    CHECK_EQ(std::string("WARN"), level_to_string(level::warn));
    CHECK_EQ(std::string("ERROR"), level_to_string(level::error));
    CHECK_EQ(std::string("FATAL"), level_to_string(level::fatal));

    // unknown level falls back to the given default
    CHECK_EQ(std::string("UNKNOWN"),
        level_to_string(static_cast<level>(99), "UNKNOWN"));
    CHECK_EQ(std::string(""), level_to_string(static_cast<level>(99)));

    level out = level::fatal;
    CHECK(level_from_string("INFO", out));
    CHECK_EQ(level::info, out);
    CHECK(level_from_string("warn", out));       // lower-case name
    CHECK_EQ(level::warn, out);
    CHECK(level_from_string("FATAL", out));      // upper-case text
    CHECK_EQ(level::fatal, out);
    CHECK(!level_from_string("verbose", out));
}

// ---------------------------------------------------------------------------
// event
// ---------------------------------------------------------------------------

static void test_event()
{
    const std::time_t before = std::time(0);
    event::sptr_type esptr =
        make_event(level::warn, "core/log.cc", 42, "test.logger", "payload");
    const std::time_t after = std::time(0);

    CHECK_EQ(::getpid(), esptr->get_pid());
    CHECK_EQ(level::warn, esptr->get_level());
    CHECK(esptr->get_thread_id() > 0);
    CHECK(esptr->get_timestamp() >= before);
    CHECK(esptr->get_timestamp() <= after);
    CHECK_EQ(std::string("core/log.cc"), esptr->get_file_name());
    CHECK_EQ(static_cast<std::size_t>(42), esptr->get_file_line());
    CHECK_EQ(std::string("test.logger"), esptr->get_logger_name());
    CHECK_EQ(std::string("payload"), esptr->get_message());
}

// ---------------------------------------------------------------------------
// formatter
// ---------------------------------------------------------------------------

static void test_formatter()
{
    event::sptr_type esptr =
        make_event(level::warn, "core/log.cc", 42, "test.logger", "message text");

    // literal-only pattern and get_pattern()
    {
        formatter f("plain text");
        CHECK_EQ(std::string("plain text"), f.get_pattern());
        CHECK_EQ(std::string("plain text"), f.format(esptr));
    }

    // default pattern
    {
        formatter f;
        CHECK_EQ(std::string(formatter::default_pattern()), f.get_pattern());
    }

    // every placeholder
    {
        formatter f("[%l][%p][%t][%f][%n][%c][%m][%T][%E]");

        std::ostringstream expected;
        expected << "[" << level_to_string(level::warn)
                 << "][" << esptr->get_pid()
                 << "][" << esptr->get_thread_id()
                 << "][core/log.cc][42][test.logger][message text]"
                 << "[\t][\n]";

        CHECK_EQ(expected.str(), f.format(esptr));
    }

    // literal percent, unknown placeholder, trailing percent
    {
        formatter f("100%% %z end%");
        CHECK_EQ(std::string("100% %z end%"), f.format(esptr));
    }

    // empty pattern
    {
        formatter f("");
        CHECK_EQ(std::string(""), f.format(esptr));
    }

    // timestamp with explicit date format
    {
        formatter f("%d{%Y}");
        CHECK_EQ(strftime_of(esptr->get_timestamp(), "%Y"), f.format(esptr));
    }

    // timestamp with default date format (with and without empty braces)
    {
        const std::string expected =
            strftime_of(esptr->get_timestamp(), "%Y-%m-%d %H:%M:%S");

        formatter f1("%d");
        CHECK_EQ(expected, f1.format(esptr));

        formatter f2("%d{}");
        CHECK_EQ(expected, f2.format(esptr));
    }

    // unmatched brace: the date uses the default and the rest stays literal
    {
        formatter f("%d{%Y");
        const std::string expected =
            strftime_of(esptr->get_timestamp(), "%Y-%m-%d %H:%M:%S") + "{%Y";
        CHECK_EQ(expected, f.format(esptr));
    }

    // literal text on both sides of a placeholder
    {
        formatter f("a%lb");
        CHECK_EQ(std::string("aWARNb"), f.format(esptr));
    }
}

// ---------------------------------------------------------------------------
// logger
// ---------------------------------------------------------------------------

class recording_sink :
    public sink_base
{
public:
    int log_count = 0;
    int reload_count = 0;
    int flush_count = 0;
    event::sptr_type last_event;

public:
    void reload() override
    {
        ++reload_count;
    }

    void flush() override
    {
        ++flush_count;
    }

    void log(event::sptr_type esptr) override
    {
        ++log_count;
        last_event = esptr;
    }
};

static void test_logger()
{
    logger lg("root");
    CHECK_EQ(std::string("root"), lg.get_name());
    CHECK_EQ(level::info, lg.get_level());
    CHECK(lg.should_log(level::info));
    CHECK(lg.should_log(level::warn));
    CHECK(!lg.should_log(level::debug));

    lg.set_level(level::debug);
    CHECK_EQ(level::debug, lg.get_level());
    CHECK(lg.should_log(level::debug));

    std::shared_ptr<recording_sink> a = std::make_shared<recording_sink>();
    std::shared_ptr<recording_sink> b = std::make_shared<recording_sink>();

    lg.add_sink(a);
    lg.add_sink(nullptr);        // null sinks are ignored

    // a sink without a formatter receives the logger's default one
    CHECK(a->get_formatter().get() != 0);
    CHECK_EQ(std::string(formatter::default_pattern()),
        a->get_formatter()->get_pattern());

    // an existing formatter is not overwritten
    formatter::sptr_type custom = std::make_shared<formatter>("custom.%m");
    b->set_formatter(custom);
    lg.add_sink(b);
    CHECK(b->get_formatter() == custom);

    // dispatch to every sink
    event::sptr_type e =
        make_event(level::debug, "core/log.cc", 7, "root", "hello");
    lg.log(e);
    CHECK_EQ(1, a->log_count);
    CHECK_EQ(1, b->log_count);
    CHECK(a->last_event == e);
    CHECK(b->last_event == e);

    // level filtering
    lg.set_level(level::warn);
    lg.log(make_event(level::debug, "f.cc", 1, "root", "filtered"));
    CHECK_EQ(1, a->log_count);
    lg.log(make_event(level::warn, "f.cc", 1, "root", "passed"));
    CHECK_EQ(2, a->log_count);

    // null event is ignored
    lg.log(event::sptr_type());
    CHECK_EQ(2, a->log_count);

    // flush / reload are forwarded
    lg.flush();
    lg.reload();
    CHECK_EQ(1, a->flush_count);
    CHECK_EQ(1, b->flush_count);
    CHECK_EQ(1, a->reload_count);

    // remove_sink
    lg.remove_sink(a);
    lg.log(make_event(level::error, "f.cc", 2, "root", "after remove"));
    CHECK_EQ(2, a->log_count);
    CHECK_EQ(3, b->log_count);

    // clear_sinks: logging does not crash and reaches nobody
    lg.clear_sinks();
    lg.log(make_event(level::error, "f.cc", 3, "root", "after clear"));
    CHECK_EQ(3, b->log_count);
}

// ---------------------------------------------------------------------------
// console_sink
// ---------------------------------------------------------------------------

static void test_console_sink()
{
    std::ostringstream captured;
    std::streambuf* old_buffer = std::cout.rdbuf(captured.rdbuf());

    {
        console_sink sink;
        sink.set_formatter(std::make_shared<formatter>("[%l] %m%E"));
        sink.log(make_event(level::info, "f.cc", 1, "root", "console message"));
        sink.flush();
        sink.reload();
    }

    // a console sink without a formatter writes nothing
    {
        console_sink sink;
        sink.log(make_event(level::info, "f.cc", 1, "root", "dropped"));
        sink.flush();
    }

    std::cout.rdbuf(old_buffer);

    CHECK_EQ(std::string("[INFO] console message\n"), captured.str());

    // end-to-end: logger installs its default formatter on the console sink
    std::ostringstream captured_by_logger;
    old_buffer = std::cout.rdbuf(captured_by_logger.rdbuf());
    {
        logger lg("root");
        std::shared_ptr<console_sink> sink = std::make_shared<console_sink>();
        lg.add_sink(sink);
        lg.log(make_event(level::error, "f.cc", 9, "root", "through logger"));
    }
    std::cout.rdbuf(old_buffer);

    CHECK(captured_by_logger.str().find("[ERROR]") != std::string::npos);
    CHECK(captured_by_logger.str().find("through logger") != std::string::npos);
}

// ---------------------------------------------------------------------------
// rotating_file_sink
// ---------------------------------------------------------------------------

static const std::string& test_dir()
{
    static const std::string dir =
        "/tmp/mindstack_log_test_" + std::to_string(::getpid());
    return dir;
}

static std::string test_path(const std::string& name)
{
    return test_dir() + "/" + name;
}

static void remove_file_set(const std::string& base, int count)
{
    std::remove(base.c_str());
    for ( int i = 1; i <= count; ++i ) {
        std::remove((base + "." + std::to_string(i)).c_str());
    }
}

static bool file_exists(const std::string& path)
{
    return ::access(path.c_str(), F_OK) == 0;
}

static std::string read_file(const std::string& path)
{
    std::ifstream in(path.c_str(), std::ios::binary);
    std::ostringstream oss;
    oss << in.rdbuf();
    return oss.str();
}

static void test_rotating_file_sink()
{
    ::mkdir(test_dir().c_str(), 0700);

    // append two messages to a fresh file
    {
        const std::string base = test_path("append.log");
        remove_file_set(base, 4);

        rotating_file_sink sink(base, 1000, 3);
        sink.set_formatter(std::make_shared<formatter>("%m%E"));
        sink.log(make_event(level::info, "f.cc", 1, "root", "one"));
        sink.log(make_event(level::info, "f.cc", 2, "root", "two"));
        sink.flush();

        CHECK_EQ(std::string("one\ntwo\n"), read_file(base));
        CHECK(!file_exists(base + ".1"));
    }

    // size-based rotation, shifting and max_file_count enforcement
    {
        const std::string base = test_path("rotate.log");
        remove_file_set(base, 4);

        rotating_file_sink sink(base, 20, 2);
        sink.set_formatter(std::make_shared<formatter>("%m%E"));
        for ( int i = 0; i < 12; ++i ) {
            sink.log(make_event(level::info, "f.cc",
                static_cast<std::size_t>(i), "root",
                "msg" + std::to_string(i)));
        }
        sink.flush();

        CHECK_EQ(std::string("msg11\n"), read_file(base));
        CHECK_EQ(std::string("msg8\nmsg9\nmsg10\n"), read_file(base + ".1"));
        CHECK_EQ(std::string("msg4\nmsg5\nmsg6\nmsg7\n"), read_file(base + ".2"));
        CHECK(!file_exists(base + ".3"));
    }

    // an empty file is never rotated away, even for an oversized message
    {
        const std::string base = test_path("empty.log");
        remove_file_set(base, 4);

        rotating_file_sink sink(base, 1, 3);
        sink.set_formatter(std::make_shared<formatter>("%m"));
        sink.log(make_event(level::info, "f.cc", 1, "root", "long message"));
        sink.flush();

        CHECK_EQ(std::string("long message"), read_file(base));
        CHECK(!file_exists(base + ".1"));
    }

    // max_file_size == 0 disables rotation
    {
        const std::string base = test_path("no_size.log");
        remove_file_set(base, 4);

        rotating_file_sink sink(base, 0, 3);
        sink.set_formatter(std::make_shared<formatter>("%m"));
        for ( int i = 0; i < 5; ++i ) {
            sink.log(make_event(level::info, "f.cc", 1, "root", "0123456789"));
        }
        sink.flush();

        CHECK_EQ(std::string("01234567890123456789012345678901234567890123456789"),
            read_file(base));
        CHECK(!file_exists(base + ".1"));
    }

    // max_file_count == 0 disables rotation
    {
        const std::string base = test_path("no_count.log");
        remove_file_set(base, 4);

        rotating_file_sink sink(base, 1, 0);
        sink.set_formatter(std::make_shared<formatter>("%m"));
        sink.log(make_event(level::info, "f.cc", 1, "root", "a"));
        sink.log(make_event(level::info, "f.cc", 2, "root", "b"));
        sink.flush();

        CHECK_EQ(std::string("ab"), read_file(base));
        CHECK(!file_exists(base + ".1"));
    }

    // reload reopens the file in append mode
    {
        const std::string base = test_path("reload.log");
        remove_file_set(base, 4);

        rotating_file_sink sink(base, 1000, 3);
        sink.set_formatter(std::make_shared<formatter>("%m"));
        sink.log(make_event(level::info, "f.cc", 1, "root", "a"));
        sink.flush();
        sink.reload();
        sink.log(make_event(level::info, "f.cc", 2, "root", "b"));
        sink.flush();

        CHECK_EQ(std::string("ab"), read_file(base));
    }

    // opening a file in a nonexistent directory throws
    CHECK_THROW(
        rotating_file_sink("/nonexistent_mindstack_dir_for_test/app.log", 100, 3),
        std::runtime_error);

    // cleanup
    remove_file_set(test_path("append.log"), 4);
    remove_file_set(test_path("rotate.log"), 4);
    remove_file_set(test_path("empty.log"), 4);
    remove_file_set(test_path("no_size.log"), 4);
    remove_file_set(test_path("no_count.log"), 4);
    remove_file_set(test_path("reload.log"), 4);
    ::rmdir(test_dir().c_str());
}

// ---------------------------------------------------------------------------

int main()
{
    test_level();
    test_event();
    test_formatter();
    test_logger();
    test_console_sink();
    test_rotating_file_sink();

    if ( g_failures != 0 ) {
        std::cerr << g_failures << " of " << g_checks
                  << " checks failed" << std::endl;
        return 1;
    }

    std::cout << "all " << g_checks << " checks passed" << std::endl;
    return 0;
}
