#include <mutex>
#include <atomic>
#include <thread>
#include <chrono>
#include <condition_variable>

#include "test.hpp"
#include "mindstack/core/worker/worker.hpp"
#include "mindstack/core/worker/detail/config.hpp"
#include "mindstack/core/worker/detail/thread_pool.hpp"

namespace
{

bool load_worker_config(const mindstack::json_type& json,
    mindstack::worker::detail::config& config, std::string& reason)
{
    return mindstack::worker::detail::load_config_from_json(
        json, config, reason);
}

bool worker_config_fails(const std::string& text)
{
    mindstack::json_type json = mindstack::test::json_parse(text);
    mindstack::worker::detail::config config;
    std::string reason;
    return !load_worker_config(json, config, reason) && !reason.empty();
}

}

TEST_CASE(worker_config)
{
    mindstack::json_type default_json;
    TEST_ASSERT(mindstack::read_json_file(
        mindstack::test::source_path("config/config.default.json"),
        default_json));

    mindstack::worker::detail::config config;
    std::string reason;
    TEST_ASSERT(load_worker_config(default_json, config, reason));
    TEST_ASSERT_EQ(config.thread_count_, std::size_t(1));

    mindstack::json_type custom =
        mindstack::test::json_parse("{\"worker\":{\"thread_count\":4}}");
    TEST_ASSERT(load_worker_config(custom, config, reason));
    TEST_ASSERT_EQ(config.thread_count_, std::size_t(4));

    mindstack::json_type empty =
        mindstack::test::json_parse("{\"worker\":{}}");
    TEST_ASSERT(load_worker_config(empty, config, reason));
    TEST_ASSERT_EQ(config.thread_count_, std::size_t(1));

    TEST_ASSERT(worker_config_fails("1"));
    TEST_ASSERT(worker_config_fails("{}"));
    TEST_ASSERT(worker_config_fails("{\"worker\":1}"));
    TEST_ASSERT(worker_config_fails(
        "{\"worker\":{\"thread_count\":\"2\"}}"));
    TEST_ASSERT(worker_config_fails(
        "{\"worker\":{\"thread_count\":0}}"));
    TEST_ASSERT(worker_config_fails(
        "{\"worker\":{\"thread_count\":-1}}"));
}

TEST_CASE(worker_thread_pool)
{
    mindstack::worker::detail::thread_pool pool;
    pool.set_thread_num(2);

    const int count = 200;
    std::atomic<int> done(0);
    std::mutex mutex;
    std::condition_variable cv;

    for ( int i = 0; i < count; ++i ) {
        pool.post([&done, &mutex, &cv]() {
            ++done;
            std::lock_guard<std::mutex> lock(mutex);
            cv.notify_all();
        });
    }

    pool.start();

    {
        std::unique_lock<std::mutex> lock(mutex);
        cv.wait_for(lock, std::chrono::seconds(5), [&done, count]() {
            return done == count;
        });
    }

    TEST_ASSERT_EQ(done.load(), count);

    std::atomic<int> after_start(0);
    pool.post([&after_start]() {
        ++after_start;
    });
    pool.stop();
    TEST_ASSERT_EQ(after_start.load(), 1);
}

TEST_CASE(worker_manager)
{
    mindstack::worker::detail::manager& manager =
        mindstack::worker::detail::manager::instance();

    TEST_ASSERT_THROW(
        manager.load_from_json(mindstack::test::json_parse("1")),
        std::runtime_error);

    mindstack::json_type config = mindstack::test::json_parse(
        "{\"worker\":{\"thread_count\":2}}");
    TEST_ASSERT_NO_THROW(manager.load_from_json(config));
    TEST_ASSERT_EQ(manager.get_config().thread_count_, std::size_t(2));
}
