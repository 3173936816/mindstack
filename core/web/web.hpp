#ifndef _MINDSTACK_CORE_WEB_WEB_HPP_
#define _MINDSTACK_CORE_WEB_WEB_HPP_

#include <memory>

#include "mindstack/core/http/http.hpp"
#include "mindstack/core/web/detail/context.hpp"
#include "mindstack/core/web/detail/component.hpp"
#include "mindstack/core/web/detail/render.hpp"
#include "mindstack/core/web/detail/schema.hpp"
#include "mindstack/core/web/detail/application.hpp"
#include "mindstack/core/web/detail/radix_router.hpp"
#include "mindstack/core/web/detail/object_registry.hpp"

namespace mindstack
{
namespace web
{

#if defined(__GNUC__) || defined(__clang__)
#define MINDSTACK_WEB_DETAIL_UNUSED __attribute__((unused))
#else
#define MINDSTACK_WEB_DETAIL_UNUSED
#endif

/*****************************************************************
 * controller
 *****************************************************************/

#define MINDSTACK_WEB_CONTROLLER_DEFINE(name)                                              \
class name##_controller

#define MINDSTACK_WEB_CONTROLLER_HANDLER(name, ...)                                        \
    static void name(                                                                      \
        ::mindstack::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED,                \
        ##__VA_ARGS__)

#define MINDSTACK_WEB_CONTROLLER_REGISTER(type, method, path, handler, ...)                \
namespace {                                                                                \
int mindstack_web_controller_register_##type##_##handler MINDSTACK_WEB_DETAIL_UNUSED =     \
    ::mindstack::web::detail::application::instance().get_router().add_route<__VA_ARGS__>( \
        (method), (path), (type##_controller::handler));                                   \
}

/*****************************************************************
 * middleware
 *****************************************************************/

#define MINDSTACK_WEB_MIDDLEWARE_DEFINE(name)                                              \
class name##_middleware :                                                                  \
    public ::mindstack::web::detail::middleware_base {                                     \
public:                                                                                    \
    void handle(                                                                           \
        ::mindstack::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED,                \
        ::mindstack::web::detail::middleware_base::next_func_type next                     \
            MINDSTACK_WEB_DETAIL_UNUSED) override;                                         \
};                                                                                         \
inline void name##_middleware::handle(                                                     \
    ::mindstack::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED,                    \
    ::mindstack::web::detail::middleware_base::next_func_type next                         \
        MINDSTACK_WEB_DETAIL_UNUSED)

#define MINDSTACK_WEB_MIDDLEWARE_USE(name, ...)                                            \
namespace {                                                                                \
int mindstack_web_middleware_use_##name MINDSTACK_WEB_DETAIL_UNUSED =                      \
    ::mindstack::web::detail::application::instance().use(                                 \
        std::make_shared<name##_middleware>(), ##__VA_ARGS__);                             \
}

/*****************************************************************
 * service
 *****************************************************************/

#define MINDSTACK_WEB_SERVICE_DEFINE(name)                                                 \
class name##_service :                                                                     \
    public ::mindstack::web::detail::service_base<name##_service>

#define MINDSTACK_WEB_SERVICE_HANDLER(name, ...)                                           \
    void name(                                                                             \
        ::mindstack::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED,                \
        ##__VA_ARGS__)

#define MINDSTACK_WEB_SERVICE_REGISTER(type)                                               \
namespace {                                                                                \
int mindstack_web_service_register_##type MINDSTACK_WEB_DETAIL_UNUSED =                    \
    ::mindstack::web::detail::application::instance().register_service<type##_service>(    \
        std::make_shared<type##_service>());                                               \
}

#define MINDSTACK_WEB_SERVICE_GET(type)                                                    \
    (::mindstack::web::detail::application::instance().get_service<type##_service>())

/*****************************************************************
 * helper
 *****************************************************************/

#define MINDSTACK_WEB_HELPER_DEFINE(name)                                                  \
class name##_helper :                                                                      \
    public ::mindstack::web::detail::helper_base<name##_helper>

#define MINDSTACK_WEB_HELPER_HANDLER(name, ...)                                            \
    void name(                                                                             \
        ::mindstack::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED,                \
        ##__VA_ARGS__)

#define MINDSTACK_WEB_HELPER_REGISTER(type)                                                \
namespace {                                                                                \
int mindstack_web_helper_register_##type MINDSTACK_WEB_DETAIL_UNUSED =                     \
    ::mindstack::web::detail::application::instance().register_helper<type##_helper>(      \
        std::make_shared<type##_helper>());                                                \
}

#define MINDSTACK_WEB_HELPER_GET(type)                                                     \
    (::mindstack::web::detail::application::instance().get_helper<type##_helper>())

}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_WEB_HPP_
