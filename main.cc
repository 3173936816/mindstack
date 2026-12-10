#include <string>
#include <thread>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <unistd.h>

#include "mindstack/core/json.hpp"
#include "mindstack/core/log/log.hpp"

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
        mindstack::core::log::detail::fetch_dispatcher().load_logger_from_json_config(config);

        // other config

    } catch ( const std::exception& e ) {
        std::cerr << "init config failed : " << e.what() << std::endl;
        return 1;
    }

    // start log thread
    std::thread log_thread = std::thread([]() {
        mindstack::core::log::detail::fetch_dispatcher().dispatch();
    });

    MINDSTACK_LOG_INFO("root") << "============== main start ==============";

    MINDSTACK_LOG_INFO("root") << "============== main exit ===============";

    // stop log thread
    mindstack::core::log::detail::fetch_dispatcher().stop_dispatch();
    log_thread.join();

    return 0;
}
