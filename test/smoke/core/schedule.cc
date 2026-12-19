#include <ctime>
#include <atomic>
#include <chrono>
#include <thread>
#include <stdexcept>

#include <croncpp/croncpp.h>

#include "mindstack/core/worker/worker.hpp"
#include "mindstack/core/schedule/schedule.hpp"

using namespace mindstack::core;
using namespace mindstack::core::schedule;

static std::atomic<int> g_timer_seq(0);

MINDSTACK_SCHEDULE_DEFINE(timer_first)
{
    if ( g_timer_seq.load() == 0 ) {
        g_timer_seq.store(1);
    }
};

MINDSTACK_SCHEDULE_DEFINE(timer_second)
{
    if ( g_timer_seq.load() == 1 ) {
        g_timer_seq.store(2);
    }
};

MINDSTACK_SCHEDULE_DEFINE(cron_noop)
{
};

int main()
{
    MINDSTACK_SCHEDULE_REGISTER_DELAY(10, timer_first);
    MINDSTACK_SCHEDULE_REGISTER_DELAY(50, timer_second);
    MINDSTACK_SCHEDULE_REGISTER_CRON("0 0 1 1 *", cron_noop);

    MINDSTACK_WROKER_WORKERS().load_config_from_json(
        json_type{{"worker", json_type{{"worker_thread_num", 1}}}});
    MINDSTACK_WROKER_WORKERS().start();

    MINDSTACK_SCHEDULE_SCHEDULER().load_config_from_json(
        json_type{{"schedule", json_type{{"enable", true}}}});
    MINDSTACK_SCHEDULE_SCHEDULER().start();

    std::this_thread::sleep_for(std::chrono::milliseconds(200));

    MINDSTACK_SCHEDULE_SCHEDULER().stop();

    MINDSTACK_WROKER_WORKERS().stop();

    if ( g_timer_seq.load() != 2 ) {
        return 1;
    }

    {
        cron::cronexpr expr = cron::make_cron("0 */15 * * * *");
        std::time_t now = std::time(0);
        std::time_t next = cron::cron_next(expr, now);

        if ( next == cron::INVALID_TIME || next <= now ) {
            return 2;
        }

        struct tm value;

        if ( ::localtime_r(&next, &value) == 0 ) {
            return 3;
        }

        if ( (value.tm_min % 15) != 0 ) {
            return 4;
        }
    }

    {
        bool thrown = false;

        try {
            cron::make_cron("bad cron");
        } catch ( const std::runtime_error& ) {
            thrown = true;
        }

        if ( !thrown ) {
            return 5;
        }
    }

    return 0;
}
