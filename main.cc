#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#include <nlohmann/json.hpp>

#include "mindstack/core/log/log.hpp"

namespace {

constexpr const char* ENV_KEY = "MNDSTACK_ENV";

inline std::string config_file(const std::string& env)
{
    return "config/config." + env + ".json";
}

}

int main()
{
    nlohmann::json config;

    try {
        // load config file
        if ( !mindstack::core::load_json_file(config_file("default"), config) ) {
            std::cerr << "cannot load default config: "
                << config_file("default") << std::endl;
            return 1;
        }

        const char* env_value = std::getenv(ENV_KEY);
        const std::string env = env_value ? env_value : "default";

        if ( env != "default" ) {
            nlohmann::json overlay;

            if ( mindstack::core::load_json_file(config_file(env), overlay) ) {
                mindstack::core::merge_json(config, overlay);
            }
        }

        // init log config
        mindstack::core::log::load_logger_from_json_config(config);
    } catch ( const std::exception& e ) {
        std::cerr << "init config failed : " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
