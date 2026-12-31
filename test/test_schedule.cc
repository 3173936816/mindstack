#include <string>
#include <memory>
#include <stdexcept>

#include <lcy/asio/io_context.hpp>

#include "test.hpp"
#include "mindstack/core/schedule/schedule.hpp"
#include "mindstack/core/schedule/detail/config.hpp"
#include "mindstack/core/schedule/detail/cron_scheduler.hpp"

namespace
{

class sample_cron_task : public mindstack::schedule::detail::cron_task_base
{
public:
    explicit sample_cron_task(const char* task_name) :
        name_(task_name) {}

    const char* name() override
    {
        return name_;
    }

    void operator()() const override {}

private:
    const char* name_;
};

bool load_schedule_config(const mindstack::json_type& json,
    mindstack::schedule::detail::config& config, std::string& reason)
{
    return mindstack::schedule::detail::load_config_from_json(
        json, config, reason);
}

bool schedule_config_fails(const std::string& text)
{
    mindstack::json_type json = mindstack::test::json_parse(text);
    mindstack::schedule::detail::config config;
    std::string reason;
    return !load_schedule_config(json, config, reason) && !reason.empty();
}

}

TEST_CASE(schedule_config)
{
    mindstack::json_type default_json;
    TEST_ASSERT(mindstack::read_json_file(
        mindstack::test::source_path("config/config.default.json"),
        default_json));

    mindstack::schedule::detail::config config;
    std::string reason;
    TEST_ASSERT(load_schedule_config(default_json, config, reason));
    TEST_ASSERT(!config.enable_);
    TEST_ASSERT(config.tasks_.empty());
    TEST_ASSERT(mindstack::schedule::detail::find_task_config(config, "x") == 0);

    mindstack::json_type custom = mindstack::test::json_parse(
        "{\"schedule\":{\"enable\":true,\"cron_tasks\":["
        "{\"name\":\"a\",\"enable\":true,\"cron_expr\":\"0 0 0 1 1 *\"},"
        "{\"name\":\"b\",\"cron_expr\":\"* * * * *\"}]}}");
    TEST_ASSERT(load_schedule_config(custom, config, reason));
    TEST_ASSERT(config.enable_);
    TEST_ASSERT_EQ(config.tasks_.size(), std::size_t(2));
    TEST_ASSERT_EQ(config.tasks_[0].name_, std::string("a"));
    TEST_ASSERT(config.tasks_[0].enable_);
    TEST_ASSERT_EQ(config.tasks_[1].name_, std::string("b"));
    TEST_ASSERT(config.tasks_[1].enable_);

    const mindstack::schedule::detail::task* found =
        mindstack::schedule::detail::find_task_config(config, "b");
    TEST_ASSERT(found != 0);
    TEST_ASSERT_EQ(found->cron_expr_, std::string("* * * * *"));
    TEST_ASSERT(mindstack::schedule::detail::find_task_config(
        config, "c") == 0);

    TEST_ASSERT(schedule_config_fails("1"));
    TEST_ASSERT(schedule_config_fails("{}"));
    TEST_ASSERT(schedule_config_fails("{\"schedule\":1}"));
    TEST_ASSERT(schedule_config_fails(
        "{\"schedule\":{\"enable\":1,\"cron_tasks\":[]}}"));
    TEST_ASSERT(schedule_config_fails(
        "{\"schedule\":{\"enable\":true}}"));
    TEST_ASSERT(schedule_config_fails(
        "{\"schedule\":{\"enable\":true,\"cron_tasks\":{}}}"));
    TEST_ASSERT(schedule_config_fails(
        "{\"schedule\":{\"enable\":true,\"cron_tasks\":[1]}}"));
    TEST_ASSERT(schedule_config_fails(
        "{\"schedule\":{\"enable\":true,\"cron_tasks\":[{}]}}"));
    TEST_ASSERT(schedule_config_fails(
        "{\"schedule\":{\"enable\":true,\"cron_tasks\":["
        "{\"name\":1,\"cron_expr\":\"* * * * *\"}]}}"));
    TEST_ASSERT(schedule_config_fails(
        "{\"schedule\":{\"enable\":true,\"cron_tasks\":["
        "{\"name\":\"a\",\"enable\":\"yes\",\"cron_expr\":\"* * * * *\"}]}}"));
    TEST_ASSERT(schedule_config_fails(
        "{\"schedule\":{\"enable\":true,\"cron_tasks\":["
        "{\"name\":\"a\"}]}}"));
    TEST_ASSERT(schedule_config_fails(
        "{\"schedule\":{\"enable\":true,\"cron_tasks\":["
        "{\"name\":\"a\",\"cron_expr\":1}]}}"));
}

TEST_CASE(schedule_cron_scheduler)
{
    lcy::asio::io_context context;
    mindstack::schedule::detail::cron_scheduler scheduler(context);

    std::shared_ptr<sample_cron_task> task =
        std::make_shared<sample_cron_task>("sample");

    TEST_ASSERT_NO_THROW(scheduler.add_cron_task("0 0 0 1 1 *", task));
    TEST_ASSERT_THROW(scheduler.add_cron_task("invalid", task),
        std::exception);
    context.stop();
}

TEST_CASE(schedule_manager)
{
    mindstack::schedule::detail::manager& manager =
        mindstack::schedule::detail::manager::instance();

    TEST_ASSERT_EQ(manager.register_cron_task(
        std::shared_ptr<mindstack::schedule::detail::cron_task_base>()), -1);
    TEST_ASSERT_EQ(manager.register_cron_task(
        std::make_shared<sample_cron_task>("mgr_task")), 0);

    TEST_ASSERT_THROW(
        manager.load_from_json(mindstack::test::json_parse(
            "{\"schedule\":{\"enable\":false,\"cron_tasks\":[]}}")),
        std::runtime_error);

    mindstack::json_type disabled = mindstack::test::json_parse(
        "{\"schedule\":{\"enable\":false,\"cron_tasks\":["
        "{\"name\":\"mgr_task\",\"enable\":true,"
        "\"cron_expr\":\"0 0 0 1 1 *\"}]}}");
    TEST_ASSERT_NO_THROW(manager.load_from_json(disabled));
    TEST_ASSERT(!manager.get_config().enable_);
    manager.start();
    manager.stop();

    mindstack::json_type task_disabled = mindstack::test::json_parse(
        "{\"schedule\":{\"enable\":true,\"cron_tasks\":["
        "{\"name\":\"mgr_task\",\"enable\":false,"
        "\"cron_expr\":\"0 0 0 1 1 *\"}]}}");
    TEST_ASSERT_NO_THROW(manager.load_from_json(task_disabled));
    manager.start();
    manager.stop();

    mindstack::json_type enabled = mindstack::test::json_parse(
        "{\"schedule\":{\"enable\":true,\"cron_tasks\":["
        "{\"name\":\"mgr_task\",\"enable\":true,"
        "\"cron_expr\":\"0 0 0 1 1 *\"}]}}");
    TEST_ASSERT_NO_THROW(manager.load_from_json(enabled));
    manager.start();
    manager.stop();
}
