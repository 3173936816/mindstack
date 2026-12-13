#ifndef __MINDSTACK_APP_SERVICE_INTERFACE_HPP__
#define __MINDSTACK_APP_SERVICE_INTERFACE_HPP__

#include "mindstack/app/service/dashboard_service.hpp"

namespace mindstack
{
namespace app
{

inline void load_app_service()
{
    MINDSTACK_WEB_REGISTER_SERVICE(dashboard_service);
}

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_SERVICE_INTERFACE_HPP__
