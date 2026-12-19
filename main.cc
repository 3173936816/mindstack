#include <string>
#include <thread>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <unistd.h>

#include <lcy/asio/ip/tcp.hpp>
#include <lcy/system/error.hpp>
#include <lcy/asio/io_context.hpp>
#include <lcy/bytra/http/http.hpp>
#include <lcy/bytra/flat_buffer.hpp>
#include <lcy/asio/socket_option.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/log/log.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/core/init/init.hpp"
#include "mindstack/core/worker/worker.hpp"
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

inline void run_server()
{
    lcy::asio::io_context context;

    lcy::asio::ip::tcp::endpoint endpoint("0.0.0.0", 8080);

    lcy::asio::ip::tcp::acceptor acceptor(
        context, endpoint,
        lcy::asio::socket_option::reuse_address(1));

    for ( ;; ) {
        lcy::asio::ip::tcp::socket socket(context);
        lcy::asio::ip::tcp::endpoint peer;
        lcy::system::error_code ec;

        acceptor.accept(socket, peer, ec);

        if ( ec ) {
            continue;
        }

        lcy::bytra::flat_buffer buffer;
        mindstack::core::request_type request;
        lcy::bytra::http::request_parser<lcy::bytra::flat_buffer> parser;

        lcy::bytra::http::read(socket, buffer, parser, request, ec);

        if ( ec ) {
            socket.close(ec);
            continue;
        }

        mindstack::core::response_type response;

        MINDSTACK_WEB_RUN_ROUTE(request, response);

        response.remove_fields("Connection");
        response.set_field("Connection", "close");

        lcy::bytra::http::write(socket, response, ec);

        socket.close(ec);
    }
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
        std::string env = env_value ? env_value : "default";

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
        MINDSTACK_WROKER_WORKERS().load_config_from_json(config);

        // init schedule config
        MINDSTACK_SCHEDULE_SCHEDULER().load_config_from_json(config);

    } catch ( const std::exception& e ) {
        std::cerr << "init config failed : " << e.what() << std::endl;
        return 1;
    }

    // load core components
    mindstack::core::init::load_core_middlewares();

    // load app components
    mindstack::app::load_app_service();
    mindstack::app::load_app_controller();
    mindstack::app::load_app_helper();
    mindstack::app::load_app_middleware();
    mindstack::app::load_app_schedule();

    // start log thread
    std::thread log_thread = std::thread([]() {
        MINDSTACK_LOG_DISPATCHER().dispatch();
    });

    // start workers threads
    MINDSTACK_WROKER_WORKERS().start();

    // start schedule thread
    std::thread schedule_thread;

    if ( MINDSTACK_SCHEDULE_SCHEDULER().schedule_enabled() ) {
        schedule_thread = std::thread([]() {
            MINDSTACK_SCHEDULE_SCHEDULER().schedule();
        });
    }

    // run server
    run_server();

    // stop schedule thread
    if ( schedule_thread.joinable() ) {
        MINDSTACK_SCHEDULE_SCHEDULER().stop_schedule();
        schedule_thread.join();
    }

    // stop workers threads
    MINDSTACK_WROKER_WORKERS().stop();

    // stop log thread
    MINDSTACK_LOG_DISPATCHER().stop_dispatch();
    log_thread.join();

    return 0;
}
