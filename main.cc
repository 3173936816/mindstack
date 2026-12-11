#include <string>
#include <thread>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <unistd.h>

#include "mindstack/core/json.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/web/web.hpp"

constexpr const char* ENV_KEY = "MINDSTACK_ENV";

inline std::string config_file(const std::string& env)
{
    return "config/config." + env + ".json";
}

inline bool schedule_enabled(const mindstack::core::json_type& config)
{
    const mindstack::core::json_type::const_iterator web_iter =
        config.find("web");

    if ( web_iter == config.end() || !web_iter->is_object() ) {
        return true;
    }

    const mindstack::core::json_type::const_iterator iter =
        web_iter->find("schedule_enable");

    if ( iter == web_iter->end() || !iter->is_boolean() ) {
        return true;
    }

    return iter->get<bool>();
}

int main()
{
    // change work dir to project root
    if ( ::chdir("..") != 0 ) {
        std::cerr << "change work dir failed" << std::endl;
        return 1;
    }

    mindstack::core::json_type config;

    try {
        // load the config for default
        if ( !mindstack::core::load_json_file(config_file("default"), config) ) {
            std::cerr << "cannot load default config: "
                << config_file("default") << std::endl;
            return 1;
        }

        // load the config for the environment
        const char* env_value = ::getenv(ENV_KEY);
        const std::string env = env_value ? env_value : "default";

        if ( env != "default" ) {
            mindstack::core::json_type overlay;

            if ( mindstack::core::load_json_file(config_file(env), overlay) ) {
                mindstack::core::merge_json(config, overlay);
            }
        }

        // init log config
        MINDSTACK_LOG_DISPATCHER().load_logger_from_json_config(config);

        // init web config
        MINDSTACK_WEB_APP().load_config_from_json(config);

    } catch ( const std::exception& e ) {
        std::cerr << "init config failed : " << e.what() << std::endl;
        return 1;
    }

    // start log thread
    std::thread log_thread = std::thread([]() {
        MINDSTACK_LOG_DISPATCHER().dispatch();
    });

    // start schedule thread
    std::thread schedule_thread;

    if ( schedule_enabled(config) ) {
        schedule_thread = std::thread([]() {
            MINDSTACK_WEB_APP().schedule();
        });
    }

    // run server

    // stop schedule thread
    if ( schedule_thread.joinable() ) {
        MINDSTACK_WEB_APP().stop_schedule();
        schedule_thread.join();
    }

    // stop log thread
    MINDSTACK_LOG_DISPATCHER().stop_dispatch();
    log_thread.join();

    return 0;
}
