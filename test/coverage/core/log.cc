#include <ctime>
#include <cstdio>
#include <memory>
#include <string>
#include <cstddef>
#include <chrono>
#include <fstream>
#include <sstream>
#include <iostream>
#include <unistd.h>
#include <stdexcept>
#include <sys/stat.h>
#include <sys/types.h>
#include <thread>

#include "mindstack/core/json.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/log/detail/logger.hpp"
#include "mindstack/core/log/detail/dispatcher.hpp"
#include "mindstack/core/log/detail/console_sink.hpp"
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

static event::sptr_type make_event(level lv,
    const std::string& file, std::size_t line,
    const std::string& logger_name, const std::string& message)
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

    // known levels ignore the default value
    CHECK_EQ(std::string("WARN"), level_to_string(level::warn, "fallback"));

    // unknown level falls back to the given default
    CHECK_EQ(std::string("UNKNOWN"),
        level_to_string(static_cast<level>(99), "UNKNOWN"));
    CHECK_EQ(std::string(""), level_to_string(static_cast<level>(99)));

    level out = level::fatal;
    CHECK(level_from_string("INFO", out));
    CHECK_EQ(level::info, out);
    CHECK(level_from_string("warn", out));       // lower-case name
    CHECK_EQ(level::warn, out);
    CHECK(level_from_string("DEBUG", out));      // upper-case text
    CHECK_EQ(level::debug, out);
    CHECK(level_from_string("trace", out));
    CHECK_EQ(level::trace, out);
    CHECK(level_from_string("ERROR", out));
    CHECK_EQ(level::error, out);
    CHECK(level_from_string("fatal", out));
    CHECK_EQ(level::fatal, out);

    // unknown names leave the output untouched
    out = level::warn;
    CHECK(!level_from_string("verbose", out));
    CHECK_EQ(level::warn, out);
    CHECK(!level_from_string("", out));
    CHECK_EQ(level::warn, out);
}

// ---------------------------------------------------------------------------
// event
// ---------------------------------------------------------------------------

static void test_event()
{
    std::time_t before = std::time(0);
    event::sptr_type esptr =
        make_event(level::warn, "core/log.cc", 42, "test.logger", "payload");
    std::time_t after = std::time(0);

    CHECK_EQ(::getpid(), esptr->get_pid());
    CHECK_EQ(level::warn, esptr->get_level());
    CHECK(esptr->get_thread_id() > 0);
    CHECK(esptr->get_timestamp() >= before);
    CHECK(esptr->get_timestamp() <= after);
    CHECK_EQ(std::string("core/log.cc"), esptr->get_file_name());
    CHECK_EQ(static_cast<std::size_t>(42), esptr->get_file_line());
    CHECK_EQ(std::string("test.logger"), esptr->get_logger_name());
    CHECK_EQ(std::string("payload"), esptr->get_message());

    // the message is the accumulated stream content
    esptr->get_oss() << " appended";
    CHECK_EQ(std::string("payload appended"), esptr->get_message());

    // an empty event and non-string stream values
    event::sptr_type empty =
        std::make_shared<event>(level::debug, "empty.cc", 0, "empty");
    CHECK_EQ(std::string(""), empty->get_message());
    empty->get_oss() << 123 << ' ' << "text";
    CHECK_EQ(std::string("123 text"), empty->get_message());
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
        CHECK_EQ(std::string(f.default_pattern()), f.get_pattern());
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

        // the parsed items are reused on every format call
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
        std::string expected =
            strftime_of(esptr->get_timestamp(), "%Y-%m-%d %H:%M:%S");

        formatter f1("%d");
        CHECK_EQ(expected, f1.format(esptr));

        formatter f2("%d{}");
        CHECK_EQ(expected, f2.format(esptr));
    }

    // unmatched brace: the date uses the default and the rest stays literal
    {
        formatter f("%d{%Y");
        std::string expected =
            strftime_of(esptr->get_timestamp(), "%Y-%m-%d %H:%M:%S") + "{%Y";
        CHECK_EQ(expected, f.format(esptr));
    }

    // literal text on both sides of a placeholder
    {
        formatter f("a%lb");
        CHECK_EQ(std::string("aWARNb"), f.format(esptr));
    }

    // adjacent placeholders
    {
        formatter f("%l%m%T%E");
        std::ostringstream expected;
        expected << level_to_string(level::warn)
                 << "message text" << '\t' << '\n';
        CHECK_EQ(expected.str(), f.format(esptr));
    }
}

// ---------------------------------------------------------------------------
// sink_base
// ---------------------------------------------------------------------------

class recording_sink :
    public sink_base
{
public:
    int log_count = 0;
    int flush_count = 0;
    event::sptr_type last_event;

public:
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

static void test_sink_base()
{
    recording_sink sink;
    CHECK(!sink.get_formatter());

    formatter::sptr_type f = std::make_shared<formatter>("%m");
    sink.set_formatter(f);
    CHECK(sink.get_formatter() == f);
    CHECK_EQ(std::string("%m"), sink.get_formatter()->get_pattern());

    sink.set_formatter(formatter::sptr_type());
    CHECK(!sink.get_formatter());
}

// ---------------------------------------------------------------------------
// logger
// ---------------------------------------------------------------------------

static void test_logger()
{
    logger lg("root");
    CHECK_EQ(std::string("root"), lg.get_name());
    CHECK_EQ(level::info, lg.get_level());
    CHECK(lg.should_log(level::info));
    CHECK(lg.should_log(level::warn));
    CHECK(lg.should_log(level::error));
    CHECK(lg.should_log(level::fatal));
    CHECK(!lg.should_log(level::debug));
    CHECK(!lg.should_log(level::trace));

    lg.set_level(level::debug);
    CHECK_EQ(level::debug, lg.get_level());
    CHECK(lg.should_log(level::debug));
    CHECK(lg.should_log(level::info));

    lg.set_level(level::fatal);
    CHECK(!lg.should_log(level::error));
    CHECK(lg.should_log(level::fatal));
    lg.set_level(level::debug);

    std::shared_ptr<recording_sink> a = std::make_shared<recording_sink>();
    std::shared_ptr<recording_sink> b = std::make_shared<recording_sink>();

    lg.add_sink(a);
    lg.add_sink(nullptr);        // null sinks are ignored

    // a sink without a formatter receives the logger's default one
    CHECK(a->get_formatter().get() != 0);
    CHECK_EQ(std::string(formatter().default_pattern()),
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
    CHECK_EQ(1, b->log_count);
    lg.log(make_event(level::warn, "f.cc", 1, "root", "passed"));
    CHECK_EQ(2, a->log_count);
    CHECK_EQ(2, b->log_count);

    // null event is ignored
    lg.log(event::sptr_type());
    CHECK_EQ(2, a->log_count);
    CHECK_EQ(2, b->log_count);

    // flush is forwarded to every sink
    lg.flush();
    CHECK_EQ(1, a->flush_count);
    CHECK_EQ(1, b->flush_count);

    // remove_sink
    lg.remove_sink(a);
    lg.log(make_event(level::error, "f.cc", 2, "root", "after remove"));
    CHECK_EQ(2, a->log_count);
    CHECK_EQ(3, b->log_count);
    lg.flush();
    CHECK_EQ(1, a->flush_count);
    CHECK_EQ(2, b->flush_count);

    // removing a sink that was never added is harmless
    lg.remove_sink(a);
    lg.remove_sink(nullptr);

    // clear_sinks: logging and flushing reach nobody
    lg.clear_sinks();
    lg.log(make_event(level::error, "f.cc", 3, "root", "after clear"));
    CHECK_EQ(3, b->log_count);
    lg.flush();
    CHECK_EQ(2, b->flush_count);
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
        CHECK(sink->get_formatter().get() != 0);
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
        std::string base = test_path("append.log");
        remove_file_set(base, 4);

        rotating_file_sink sink(base, 1000, 3);
        sink.set_formatter(std::make_shared<formatter>("%m%E"));
        sink.log(make_event(level::info, "f.cc", 1, "root", "one"));
        sink.log(make_event(level::info, "f.cc", 2, "root", "two"));
        sink.flush();

        CHECK_EQ(std::string("one\ntwo\n"), read_file(base));
        CHECK(!file_exists(base + ".1"));
    }

    // a sink without a formatter writes nothing
    {
        std::string base = test_path("no_formatter.log");
        remove_file_set(base, 1);

        rotating_file_sink sink(base, 1000, 3);
        sink.log(make_event(level::info, "f.cc", 1, "root", "dropped"));
        sink.flush();

        CHECK(file_exists(base));
        CHECK_EQ(std::string(""), read_file(base));
    }

    // pending output is flushed when the sink is destroyed
    {
        std::string base = test_path("destructor.log");
        remove_file_set(base, 4);
        {
            rotating_file_sink sink(base, 1000, 3);
            sink.set_formatter(std::make_shared<formatter>("%m"));
            sink.log(make_event(level::info, "f.cc", 1, "root", "buffered"));
        }
        CHECK_EQ(std::string("buffered"), read_file(base));
    }

    // an existing file is reopened in append mode
    {
        std::string base = test_path("append_existing.log");
        remove_file_set(base, 4);
        {
            rotating_file_sink sink(base, 1000, 3);
            sink.set_formatter(std::make_shared<formatter>("%m"));
            sink.log(make_event(level::info, "f.cc", 1, "root", "first"));
        }
        {
            rotating_file_sink sink(base, 1000, 3);
            sink.set_formatter(std::make_shared<formatter>("%m"));
            sink.log(make_event(level::info, "f.cc", 2, "root", "second"));
        }
        CHECK_EQ(std::string("firstsecond"), read_file(base));
    }

    // rotation takes the size of an existing file into account
    {
        std::string base = test_path("existing_rotate.log");
        remove_file_set(base, 4);
        {
            rotating_file_sink sink(base, 1000, 3);
            sink.set_formatter(std::make_shared<formatter>("%m"));
            sink.log(make_event(level::info, "f.cc", 1, "root", "1234567890"));
            sink.flush();
        }
        {
            rotating_file_sink sink(base, 12, 2);
            sink.set_formatter(std::make_shared<formatter>("%m"));
            sink.log(make_event(level::info, "f.cc", 2, "root", "ab"));
            sink.log(make_event(level::info, "f.cc", 3, "root", "cd"));
            sink.flush();
        }
        CHECK_EQ(std::string("cd"), read_file(base));
        CHECK_EQ(std::string("1234567890ab"), read_file(base + ".1"));
    }

    // exactly max_file_size does not rotate, one more byte does
    {
        std::string base = test_path("boundary.log");
        remove_file_set(base, 4);

        rotating_file_sink sink(base, 5, 2);
        sink.set_formatter(std::make_shared<formatter>("%m"));
        sink.log(make_event(level::info, "f.cc", 1, "root", "12345"));
        sink.flush();
        CHECK_EQ(std::string("12345"), read_file(base));
        CHECK(!file_exists(base + ".1"));

        sink.log(make_event(level::info, "f.cc", 2, "root", "6"));
        sink.flush();

        CHECK_EQ(std::string("6"), read_file(base));
        CHECK_EQ(std::string("12345"), read_file(base + ".1"));
    }

    // size-based rotation, shifting and max_file_count enforcement
    {
        std::string base = test_path("rotate.log");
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

    // max_file_count == 1 keeps a single, overwritten backup
    {
        std::string base = test_path("one_backup.log");
        remove_file_set(base, 4);

        rotating_file_sink sink(base, 5, 1);
        sink.set_formatter(std::make_shared<formatter>("%m"));
        sink.log(make_event(level::info, "f.cc", 1, "root", "12345"));
        sink.log(make_event(level::info, "f.cc", 2, "root", "6"));
        sink.log(make_event(level::info, "f.cc", 3, "root", "789012"));
        sink.flush();

        CHECK_EQ(std::string("789012"), read_file(base));
        CHECK_EQ(std::string("6"), read_file(base + ".1"));
        CHECK(!file_exists(base + ".2"));
    }

    // an empty file is never rotated away, even for an oversized message
    {
        std::string base = test_path("empty.log");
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
        std::string base = test_path("no_size.log");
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
        std::string base = test_path("no_count.log");
        remove_file_set(base, 4);

        rotating_file_sink sink(base, 1, 0);
        sink.set_formatter(std::make_shared<formatter>("%m"));
        sink.log(make_event(level::info, "f.cc", 1, "root", "a"));
        sink.log(make_event(level::info, "f.cc", 2, "root", "b"));
        sink.flush();

        CHECK_EQ(std::string("ab"), read_file(base));
        CHECK(!file_exists(base + ".1"));
    }

    // opening a file in a nonexistent directory throws
    CHECK_THROW(
        rotating_file_sink("/nonexistent_mindstack_dir_for_test/app.log", 100, 3),
        std::runtime_error);

    // cleanup
    remove_file_set(test_path("append.log"), 4);
    remove_file_set(test_path("no_formatter.log"), 4);
    remove_file_set(test_path("destructor.log"), 4);
    remove_file_set(test_path("append_existing.log"), 4);
    remove_file_set(test_path("existing_rotate.log"), 4);
    remove_file_set(test_path("boundary.log"), 4);
    remove_file_set(test_path("rotate.log"), 4);
    remove_file_set(test_path("one_backup.log"), 4);
    remove_file_set(test_path("empty.log"), 4);
    remove_file_set(test_path("no_size.log"), 4);
    remove_file_set(test_path("no_count.log"), 4);
    ::rmdir(test_dir().c_str());
}

// ---------------------------------------------------------------------------
// dispatcher: load_logger_from_json_config
// ---------------------------------------------------------------------------

static const std::string& config_test_dir()
{
    static const std::string dir =
        "/tmp/mindstack_log_config_test_" + std::to_string(::getpid());
    return dir;
}

static std::string config_test_path(const std::string& name)
{
    return config_test_dir() + "/" + name;
}

static bool load_config_throws(const std::string& text, std::string& message)
{
    try {
        mindstack::core::json_type cfg =
            mindstack::core::json_type::parse(text);
        fetch_dispatcher().load_logger_from_json_config(cfg);
    } catch ( const std::runtime_error& e ) {
        message = e.what();
        return true;
    }
    return false;
}

static void test_dispatcher_config()
{
    ::mkdir(config_test_dir().c_str(), 0700);

    std::string log_file = config_test_path("app.log");
    std::remove(log_file.c_str());

    std::string config_text =
        "{\n"
        "    \"log\": {\n"
        "        \"formatters\": {\n"
        "            \"verbose\": \"[%l][%c] %m%E\",\n"
        "            \"short\": { \"pattern\": \"%m\" }\n"
        "        },\n"
        "        \"sinks\": {\n"
        "            \"console\": { \"type\": \"console\" },\n"
        "            \"file\": {\n"
        "                \"type\": \"rotating_file\",\n"
        "                \"file\": \"" + log_file + "\",\n"
        "                \"max_file_size\": 1048576,\n"
        "                \"max_file_count\": 2,\n"
        "                \"formatter\": \"verbose\"\n"
        "            }\n"
        "        },\n"
        "        \"loggers\": {\n"
        "            \"cfg_root\": {\n"
        "                \"level\": \"TRACE\",\n"
        "                \"sinks\": [\"console\", \"file\"]\n"
        "            },\n"
        "            \"cfg_business\": {\n"
        "                \"level\": \"info\",\n"
        "                \"formatter\": \"%m%E\",\n"
        "                \"sinks\": [\"file\"]\n"
        "            },\n"
        "            \"cfg_default\": { \"sinks\": [] }\n"
        "        }\n"
        "    }\n"
        "}\n";

    mindstack::core::json_type config =
        mindstack::core::json_type::parse(config_text);

    dispatcher& disp = fetch_dispatcher();
    disp.load_logger_from_json_config(config);

    logger::sptr_type root = disp.get_logger("cfg_root");
    logger::sptr_type business = disp.get_logger("cfg_business");
    logger::sptr_type defaults = disp.get_logger("cfg_default");

    CHECK(root.get() != 0);
    CHECK(business.get() != 0);
    CHECK(defaults.get() != 0);
    CHECK_EQ(level::trace, root->get_level());
    CHECK_EQ(level::info, business->get_level());
    CHECK_EQ(level::info, defaults->get_level());   // 缺省 level 为 info
    CHECK(disp.get_logger("cfg_missing").get() == 0);

    // 两个 logger 引用同一个 file sink，同步写应落在同一个文件里；
    // sink 级 formatter 优先于 logger 级 formatter
    std::ostringstream console_capture;
    std::streambuf* old_buffer = std::cout.rdbuf(console_capture.rdbuf());

    root->log(make_event(level::info, "f.cc", 1, "cfg_root", "root-line"));
    business->log(make_event(level::info, "f.cc", 2, "cfg_business",
        "business-line"));

    std::cout.rdbuf(old_buffer);

    root->flush();
    business->flush();

    std::string content = read_file(log_file);
    CHECK(content.find("[INFO][cfg_root] root-line") != std::string::npos);
    CHECK(content.find("[INFO][cfg_business] business-line")
        != std::string::npos);

    // console sink 只挂在 cfg_root 上
    CHECK(console_capture.str().find("root-line") != std::string::npos);
    CHECK(console_capture.str().find("business-line") == std::string::npos);

    // 错误场景：都应抛出 runtime_error
    std::string message;

    CHECK(load_config_throws("{\"log\": 1}", message));
    CHECK(load_config_throws(
        "{\"log\": {\"loggers\": {\"x\": {\"level\": \"verbose\"}}}}",
        message));
    CHECK(load_config_throws(
        "{\"log\": {\"loggers\": {\"x\": {\"sinks\": [\"nope\"]}}}}",
        message));
    CHECK(load_config_throws(
        "{\"log\": {\"sinks\": {\"s\": {\"type\": \"bogus\"}}}}",
        message));
    CHECK(load_config_throws(
        "{\"log\": {\"sinks\": {\"f\": {\"type\": \"rotating_file\", "
        "\"file\": \"/nonexistent_mindstack_dir_for_test/app.log\"}}}}",
        message));
    CHECK(load_config_throws(
        "{\"log\": {\"loggers\": {\"x\": {\"formatter\": \"nope\", "
        "\"sinks\": []}}}}",
        message));
    CHECK(load_config_throws("{\"log\": {}}", message));  // 缺 loggers
    CHECK(!load_config_throws(
        "{\"log\": {\"loggers\": {}, \"flush_interval\": 5000}}", message));
    CHECK(load_config_throws(
        "{\"log\": {\"loggers\": {}, \"flush_interval\": \"fast\"}}",
        message));
    CHECK(load_config_throws(
        "{\"log\": {\"loggers\": {}, \"flush_interval\": 1.5}}", message));
    CHECK(load_config_throws(
        "{\"log\": {\"loggers\": {}, \"flush_interval\": true}}", message));
    CHECK(load_config_throws(
        "{\"log\": {\"loggers\": {}, \"flush_interval\": 0}}", message));
    CHECK(load_config_throws(
        "{\"log\": {\"loggers\": {}, \"flush_interval\": -1}}", message));

    CHECK_THROW(fetch_dispatcher().load_logger_from_json_config(
        mindstack::core::json_type()), std::runtime_error);

    ::remove(log_file.c_str());
    ::rmdir(config_test_dir().c_str());
}

static bool wait_for_content(const std::string& path,
    const std::string& needle)
{
    for ( int i = 0; i < 200; ++i ) {
        if ( read_file(path).find(needle) != std::string::npos ) {
            return true;
        }

        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    return false;
}

static void test_flush_timer()
{
    ::mkdir(test_dir().c_str(), 0700);

    std::string log_file = test_path("flush_timer.log");
    remove_file_set(log_file, 2);

    std::string config_text =
        "{"
        "\"log\": {"
        "\"sinks\": {"
        "\"file\": {"
        "\"type\": \"rotating_file\","
        "\"file\": \"" + log_file + "\","
        "\"max_file_size\": 1048576,"
        "\"max_file_count\": 2"
        "}"
        "},"
        "\"loggers\": {"
        "\"flush_root\": {"
        "\"level\": \"trace\","
        "\"sinks\": [\"file\"]"
        "}"
        "},"
        "\"flush_interval\": 50"
        "}"
        "}";

    dispatcher& disp = fetch_dispatcher();
    disp.load_logger_from_json_config(
        mindstack::core::json_type::parse(config_text));

    std::thread log_thread([&disp]() {
        disp.dispatch();
    });

    MINDSTACK_LOG_INFO("flush_root") << "flush-line-one";

    CHECK(wait_for_content(log_file, "flush-line-one"));

    MINDSTACK_LOG_INFO("flush_root") << "flush-line-two";

    CHECK(wait_for_content(log_file, "flush-line-two"));

    disp.stop_dispatch();
    log_thread.join();

    std::string content = read_file(log_file);
    CHECK(content.find("flush-line-one") != std::string::npos);
    CHECK(content.find("flush-line-two") != std::string::npos);

    remove_file_set(log_file, 2);
}

// ---------------------------------------------------------------------------

int main()
{
    run_test("level", test_level);
    run_test("event", test_event);
    run_test("formatter", test_formatter);
    run_test("sink_base", test_sink_base);
    run_test("logger", test_logger);
    run_test("console_sink", test_console_sink);
    run_test("rotating_file_sink", test_rotating_file_sink);
    run_test("dispatcher_config", test_dispatcher_config);
    run_test("flush_timer", test_flush_timer);

    if ( g_failures != 0 ) {
        std::cerr << g_failures << " of " << g_checks
                  << " checks failed" << std::endl;
        return 1;
    }

    std::cout << "all " << g_checks << " checks passed" << std::endl;
    return 0;
}
