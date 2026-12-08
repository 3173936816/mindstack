#include <string>
#include <cstdlib>
#include <fstream>
#include <iostream>

#include "mindstack/core/json.hpp"
#include "mindstack/core/log/log.hpp"

constexpr const char* ENV_KEY = "MINDSTACK_ENV";

inline std::string config_file(const std::string& env)
{
    return "config/config." + env + ".json";
}

int main()
{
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
        mindstack::core::log::load_logger_from_json_config(config);

        // other config

    } catch ( const std::exception& e ) {
        std::cerr << "init config failed : " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
