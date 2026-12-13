#ifndef __MINDSTACK_APP_CONTROLLER_INTERFACE_HPP__
#define __MINDSTACK_APP_CONTROLLER_INTERFACE_HPP__

#include "mindstack/app/controller/home.hpp"

namespace mindstack
{
namespace app
{

inline void load_app_controller()
{
    typedef mindstack::core::method_type method_type;

    MINDSTACK_WEB_REGISTER_CONTROLLER(home_controller, method_type::get, "/", index);
    MINDSTACK_WEB_REGISTER_CONTROLLER(home_controller, method_type::get, "/healthz", healthz);
    MINDSTACK_WEB_REGISTER_CONTROLLER(home_controller, method_type::get, "/dashboard", dashboard);
    MINDSTACK_WEB_REGISTER_CONTROLLER(home_controller, method_type::get, "/status", status);
    MINDSTACK_WEB_REGISTER_CONTROLLER(home_controller, method_type::get, "/greet/:name", greet);
}

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_CONTROLLER_CONTROLLER_INTERFACE_HPP__
