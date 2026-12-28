#include <string>
#include <fstream>
#include <iostream>
#include <exception>

#include "mindstack/core/json.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/util/json_tool.hpp"

int main()
{
    std::string path = "../config/config.default.json";

    mindstack::json_type jconfig;
    if ( !mindstack::util::read_json_file(path, jconfig) ) {
        std::cerr << "load config file error : " << std::endl;
        return 1;       
    }

    try {
        mindstack::log::detail::dispatcher::instance().load_from_json(jconfig);
    } catch ( const std::exception& e ) {
        std::cerr << "Load config error : " << e.what() << std::endl;
        return 1;
    }

    mindstack::log::detail::dispatcher::instance().start();

    MINDSTACK_LOG_WARN("root", "mindstack is {}", "ok");
    MINDSTACK_LOG_CRITICAL("access", "mindstack is {}", "ok");

    mindstack::log::detail::dispatcher::instance().stop();

    return 0;
}
