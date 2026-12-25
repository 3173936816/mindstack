#include <atomic>
#include <chrono>
#include <thread>
#include <iostream>
#include <stdexcept>

#include "mindstack/core/json.hpp"
#include "mindstack/core/worker/worker.hpp"
#include "mindstack/core/schedule/schedule.hpp"

using namespace mindstack::core;
using namespace mindstack::core::schedule::detail;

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

static void test_scheduler_config()
{
    scheduler& instance = fetch_scheduler();

    CHECK_THROW(instance.load_config_from_json(json_type::array()),
        std::runtime_error);
    CHECK_THROW(instance.load_config_from_json(
        json_type{{"schedule", "no"}}), std::runtime_error);

    instance.load_config_from_json(json_type::object());
    CHECK(instance.get_config().is_object());

    instance.load_config_from_json(json_type{
        {"schedule", json_type{{"enable", true}}}});
    CHECK(instance.get_config().at("enable").get<bool>());

    instance.load_config_from_json(json_type{
        {"schedule", json_type{{"enable", false}}}});
    CHECK(!instance.get_config().at("enable").get<bool>());

    instance.load_config_from_json(json_type{
        {"schedule", json_type{{"enable", "no"}}}});
    CHECK(instance.get_config().is_object());

    instance.load_config_from_json(json_type{
        {"schedule", json_type::object()}});
    CHECK(instance.get_config().is_object());
}

static void test_timer_scheduler()
{
    MINDSTACK_WORKER_WORKERS().load_config_from_json(
        json_type{{"worker", json_type{{"worker_thread_num", 1}}}});
    MINDSTACK_WORKER_WORKERS().start();

    timer_scheduler scheduler;

    CHECK_THROW(scheduler.add_cron("bad cron", []() {}),
        std::runtime_error);

    scheduler.add_cron("0 0 1 1 *", []() {});

    std::atomic<int> scheduled(0);
    std::atomic<int> cron_fired(0);

    scheduler.add_schedule(10, [&scheduled]() {
        scheduled.fetch_add(1);
    });

    scheduler.add_cron("* * * * * *", [&cron_fired]() {
        cron_fired.fetch_add(1);
    });

    std::thread runner([&scheduler]() {
        scheduler.run();
    });

    auto deadline = std::chrono::steady_clock::now()
        + std::chrono::seconds(3);

    while ( std::chrono::steady_clock::now() < deadline
        && ( scheduled.load() == 0 || cron_fired.load() == 0 ) ) {
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
    }

    scheduler.stop();
    runner.join();

    MINDSTACK_WORKER_WORKERS().stop();

    CHECK(scheduled.load() >= 1);
    CHECK(cron_fired.load() >= 1);
}

int main()
{
    run_test("scheduler_config", test_scheduler_config);
    run_test("timer_scheduler", test_timer_scheduler);

    if ( g_failures != 0 ) {
        std::cerr << g_failures << " of " << g_checks
                  << " checks failed" << std::endl;
        return 1;
    }

    std::cout << "all " << g_checks << " checks passed" << std::endl;
    return 0;
}
