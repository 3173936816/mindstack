#include <string>
#include <csignal>
#include <cerrno>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <exception>
#include <unistd.h>

#include <lcy/system/error.hpp>
#include <lcy/asio/io_context.hpp>
#include <lcy/asio/signal_set.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/core/version.hpp"
#include "mindstack/core/init/init.hpp"
#include "mindstack/core/utils/path.hpp"
#include "mindstack/core/worker/worker.hpp"
#include "mindstack/core/network/network.hpp"
#include "mindstack/core/schedule/schedule.hpp"

#include "mindstack/app/all.hpp"

constexpr const char* ENV_KEY = "MINDSTACK_ENV";

inline std::string config_file(const std::string& env)
{
    return "config/config." + env + ".json";
}

int main()
{
    // locate project root and change work dir
    std::string cwd = mindstack::utils::current_work_dir();
    std::string work_dir = mindstack::utils::find_project_root(
        cwd, mindstack::utils::executable_dir());

    if ( work_dir.empty() ) {
        std::cerr << "cannot locate project root (config/config.default.json), "
            << "work dir : " << (cwd.empty() ? "unknown" : cwd) << std::endl;
        return 1;
    }

    if ( work_dir != cwd && ::chdir(work_dir.c_str()) != 0 ) {
        std::cerr << "change work dir failed : " << work_dir
            << " : " << std::strerror(errno) << std::endl;
        return 1;
    }

    // get env from ENV_KEY
    const char* env_value = ::getenv(ENV_KEY);
    std::string env = env_value ? env_value : "default";

    mindstack::json_type config;
    bool overlay_loaded = false;

    try {
        // load the config for default
        if ( !mindstack::read_json_file(config_file("default"), config) ) {
            std::cerr << "cannot load default config : "
                << config_file("default") << std::endl;
            return 1;
        }

        // load the config for the environment
        if ( env != "default" ) {
            mindstack::json_type overlay;

            if ( mindstack::read_json_file(config_file(env), overlay) ) {
                mindstack::merge_json(config, overlay);
                overlay_loaded = true;
            } else {
                std::cerr << "warning: cannot load config overlay : "
                    << config_file(env) << std::endl;
            }
        }

        // init log config
        mindstack::log::detail::manager::instance().load_from_json(config);

        // init worker config
        mindstack::worker::detail::manager::instance().load_from_json(config);

        // init schedule config
        mindstack::schedule::detail::manager::instance().load_from_json(config);

        // init web config
        mindstack::web::detail::manager::instance().load_from_json(config);

        // init network config
        mindstack::network::detail::manager::instance().load_from_json(config);
    } catch ( const std::exception& e ) {
        std::cerr << "init failed : " << e.what() << std::endl;
        return 1;
    }

    // init global
    mindstack::init::init();

    // register exit signal
    lcy::asio::io_context signal_ioc;
    lcy::asio::signal_set signals(signal_ioc, { SIGINT });

    signals.async_wait([&env](lcy::system::error_code ec, int signum) {
        if ( ec ) {
            MINDSTACK_LOG_INFO("root", "signal error : {}", ec.message());
            return;
        }

        MINDSTACK_LOG_INFO("root",
            "receive signal {}, server {{ pid : {}, env : {} }} will exit",
            signum, ::getpid(), env);
    });

    // start log thread
    mindstack::log::detail::manager::instance().start();

    MINDSTACK_LOG_INFO("root",
        "server start on pid : {}, version : {}, env : {}, work dir : {}",
        ::getpid(), mindstack::version(), env, work_dir);

    MINDSTACK_LOG_INFO("root",
        "config file : default='{}', overlay='{}'",
        config_file("default"),
        overlay_loaded ? config_file(env) : std::string("(none)"));

    const mindstack::json_type& log_cfg = mindstack::get_json_object(config, "log");

    MINDSTACK_LOG_INFO("root",
        "log config : enable={}, queue_size={}, thread_count={}, "
        "flush_interval_sec={}, sinks={}, loggers={}",
        log_cfg.value("enable", false),
        log_cfg.value("queue_size", std::size_t(0)),
        log_cfg.value("thread_count", std::size_t(0)),
        log_cfg.value("flush_interval_sec", std::size_t(0)),
        mindstack::get_json_array_size(log_cfg, "sinks"),
        mindstack::get_json_array_size(log_cfg, "loggers"));

    const mindstack::json_type& worker_cfg = mindstack::get_json_object(config, "worker");

    MINDSTACK_LOG_INFO("root",
        "worker config : thread_count={}",
        worker_cfg.value("thread_count", std::size_t(0)));

    const mindstack::json_type& schedule_cfg = mindstack::get_json_object(config, "schedule");

    MINDSTACK_LOG_INFO("root",
        "schedule config : enable={}, cron_tasks={}",
        schedule_cfg.value("enable", false),
        mindstack::get_json_array_size(schedule_cfg, "cron_tasks"));

    const mindstack::json_type& web_cfg = mindstack::get_json_object(config, "web");
    bool cors_enable = false;

    if ( web_cfg.contains("cors") && web_cfg.at("cors").is_object() ) {
        cors_enable = web_cfg.at("cors").value("enable", false);
    }

    MINDSTACK_LOG_INFO("root",
        "web config : static_path='{}', not_found_page='{}', cors_enable={}",
        web_cfg.value("static_path", std::string()),
        web_cfg.value("not_found_page", std::string()),
        cors_enable);

    const mindstack::network::detail::config& net_cfg =
        mindstack::network::detail::manager::instance().get_config();

    MINDSTACK_LOG_INFO("root",
        "network config : thread_count={}, http={}:{}, "
        "header_limit={}, body_limit={}",
        net_cfg.thread_count_, net_cfg.ip_, net_cfg.port_,
        net_cfg.header_limit_, net_cfg.body_limit_);

    // start workers threads
    MINDSTACK_LOG_INFO("root",
        "worker threads starting : count={}",
        worker_cfg.value("thread_count", std::size_t(0)));

    mindstack::worker::detail::manager::instance().start();

    // start schedule thread
    MINDSTACK_LOG_INFO("root", "schedule thread starting : enable={}",
        schedule_cfg.value("enable", false));

    mindstack::schedule::detail::manager::instance().start();

    // start network
    MINDSTACK_LOG_INFO("root",
        "network threads starting : count={}, http={}:{}",
        net_cfg.thread_count_, net_cfg.ip_, net_cfg.port_);

    mindstack::network::detail::manager::instance().start();

    MINDSTACK_LOG_INFO("root",
        "http server listening on {}:{}", net_cfg.ip_, net_cfg.port_);

    MINDSTACK_LOG_INFO("root", "server started");

    // wait for exit signal
    signal_ioc.run();

    MINDSTACK_LOG_INFO("root", "server stopping");

    // stop network
    mindstack::network::detail::manager::instance().stop();

    // stop schedule thread
    mindstack::schedule::detail::manager::instance().stop();

    // stop workers threads
    mindstack::worker::detail::manager::instance().stop();

    // stop log thread
    mindstack::log::detail::manager::instance().stop();

    // uninit global
    mindstack::init::uninit();

    return 0;
}
