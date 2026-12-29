#ifndef _MINDSTACK_CORE_SCHEDULE_SCHEDULE_HPP_
#define _MINDSTACK_CORE_SCHEDULE_SCHEDULE_HPP_

#include <memory>

#include "mindstack/core/schedule/detail/manager.hpp"
#include "mindstack/core/schedule/detail/cron_task_base.hpp"

#define MINDSTACK_SCHEDULE_DEFINE(cron_task_name)                          \
class cron_task_name :                                                     \
    public ::mindstack::schedule::detail::cron_task_base {                 \
public:                                                                    \
    const char* name() override                                            \
    {                                                                      \
        return #cron_task_name;                                            \
    }                                                                      \
    void operator()() const override;                                      \
};                                                                         \
void cron_task_name::operator()() const


#define MINDSTACK_SCHEDULE_REGISTER(cron_task_name)                        \
namespace {                                                                \
int mindstack_schedule_register_##cron_task_name =                         \
    ::mindstack::schedule::detail::manager::instance().register_cron_task( \
        std::make_shared<cron_task_name>());                               \
}

#endif  // _MINDSTACK_CORE_SCHEDULE_SCHEDULE_HPP_
