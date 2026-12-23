#include <string>
#include <thread>
#include <csignal>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <unistd.h>
#include <functional>

#include <lcy/asio/ip/tcp.hpp>
#include <lcy/system/error.hpp>
#include <lcy/asio/signal_set.hpp>
#include <lcy/asio/io_context.hpp>
#include <lcy/bytra/http/http.hpp>
#include <lcy/bytra/flat_buffer.hpp>
#include <lcy/asio/socket_option.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/db/redis/redis.hpp"
#include "mindstack/core/db/mysql/mysql.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/core/init/init.hpp"
#include "mindstack/core/worker/worker.hpp"
#include "mindstack/core/network/network.hpp"
#include "mindstack/core/schedule/schedule.hpp"
#include "mindstack/app/helper/helper_interface.hpp"
#include "mindstack/app/service/service_interface.hpp"
#include "mindstack/app/schedule/schedule_interface.hpp"
#include "mindstack/app/controller/controller_interface.hpp"
#include "mindstack/app/middleware/middleware_interface.hpp"

constexpr const char* ENV_KEY = "MINDSTACK_ENV";

inline std::string config_file(const std::string& env)
{
    return "config/config." + env + ".json";
}

int main()
{
    // change work dir to project root
    if ( ::chdir("..") != 0 ) {
        std::cerr << "change work dir failed" << std::endl;
        return 1;
    }

    // get env from ENV_KEY
    const char* env_value = ::getenv(ENV_KEY);
    std::string env = env_value ? env_value : "default";

    try {
        mindstack::core::json_type config;

        // load the config for default
        if ( !mindstack::core::load_json_file(config_file("default"), config) ) {
            std::cerr << "cannot load default config: "
                << config_file("default") << std::endl;
            return 1;
        }

        // load the config for the environment
        if ( env != "default" ) {
            mindstack::core::json_type overlay;

            if ( mindstack::core::load_json_file(config_file(env), overlay) ) {
                mindstack::core::merge_json(config, overlay);
            }
        }

        // init log config
        MINDSTACK_LOG_DISPATCHER().load_config_from_json(config);

        // init web config
        MINDSTACK_WEB_APPLICATION().load_config_from_json(config);

        // init workers config
        MINDSTACK_WORKER_WORKERS().load_config_from_json(config);

        // init schedule config
        MINDSTACK_SCHEDULE_SCHEDULER().load_config_from_json(config);

        // init network config
        MINDSTACK_NETWORK_SERVER().load_config_from_json(config);

        // init MYSQL config
        MINDSTACK_DB_MYSQL_POOL().load_config_from_json(config);

        // start MYSQL pool
        MINDSTACK_DB_MYSQL_POOL().start();

        // init REDIS config
        MINDSTACK_DB_REDIS_POOL().load_config_from_json(config);

        // start REDIS pool
        MINDSTACK_DB_REDIS_POOL().start();

    } catch ( const std::exception& e ) {
        std::cerr << "init failed : " << e.what() << std::endl;
        return 1;
    }

    MINDSTACK_LOG_INFO("root") << "server start on pid : "
        << ::getpid() << ", env : " << env << ", work dir : " << ::getcwd(0, 0);

    // load core components
    mindstack::core::init::load_core_middlewares();

    // load app components
    mindstack::app::load_app_service();
    mindstack::app::load_app_controller();
    mindstack::app::load_app_helper();
    mindstack::app::load_app_middleware();
    mindstack::app::load_app_schedule();

    // register exit signal
    lcy::asio::io_context signal_ioc;
    lcy::asio::signal_set signals(signal_ioc, { SIGINT });

    signals.async_wait([&signal_ioc, &env](lcy::system::error_code ec, int signum) {
        if ( ec ) {
            MINDSTACK_LOG_INFO("root") << "signal error : " << ec.message();
            return;
        }

        MINDSTACK_LOG_INFO("root") << "receive signal " << signum
            << ", server { pid : " << ::getpid() << ", env : " << env << " } will exit";
    });

    // start log thread
    MINDSTACK_LOG_DISPATCHER().start();

    // start workers threads
    MINDSTACK_WORKER_WORKERS().start();

    // start schedule thread
    MINDSTACK_SCHEDULE_SCHEDULER().start();

    // start network server
    MINDSTACK_NETWORK_SERVER().start();

    // wait for exit signal
    signal_ioc.run();

    // stop network server
    MINDSTACK_NETWORK_SERVER().stop();

    // stop schedule thread
    MINDSTACK_SCHEDULE_SCHEDULER().stop();

    // stop workers threads
    MINDSTACK_WORKER_WORKERS().stop();

    // stop MYSQL pool
    MINDSTACK_DB_MYSQL_POOL().stop();

    // stop REDIS pool
    MINDSTACK_DB_REDIS_POOL().stop();

    // stop log thread
    MINDSTACK_LOG_DISPATCHER().stop();

    return 0;
}
