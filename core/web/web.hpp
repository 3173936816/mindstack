#ifndef _MINDSTACK_CORE_WEB_WEB_HPP_
#define _MINDSTACK_CORE_WEB_WEB_HPP_

#include <memory>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/http/http.hpp"
#include "mindstack/core/web/detail/context.hpp"
#include "mindstack/core/web/detail/component.hpp"
#include "mindstack/core/web/detail/render.hpp"
#include "mindstack/core/web/detail/schema.hpp"
#include "mindstack/core/web/detail/manager.hpp"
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

#define MINDSTACK_WEB_DETAIL_CONCAT_IMPL(a, b) a##b
#define MINDSTACK_WEB_DETAIL_CONCAT(a, b) MINDSTACK_WEB_DETAIL_CONCAT_IMPL(a, b)

/*****************************************************************
 * controller
 *****************************************************************/

#define MINDSTACK_WEB_CONTROLLER_DEFINE(name)                                 \
class name :                                                                  \
    private ::mindstack::noncopyable

#define MINDSTACK_WEB_CONTROLLER_HANDLER(name, ...)                           \
    static void name(                                                         \
        ::mindstack::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED,   \
        ##__VA_ARGS__)

#define MINDSTACK_WEB_CONTROLLER_REGISTER(method, path, handler, ...)         \
namespace {                                                                   \
int MINDSTACK_WEB_DETAIL_CONCAT(mindstack_web_controller_register_, __LINE__) \
    MINDSTACK_WEB_DETAIL_UNUSED =                                             \
    ::mindstack::web::detail::manager::instance().get_router().add_route(     \
        (method), (path), (handler), ##__VA_ARGS__);                          \
}

/*****************************************************************
 * middleware
 *****************************************************************/

#define MINDSTACK_WEB_MIDDLEWARE_DEFINE(name)                                 \
class name :                                                                  \
    public ::mindstack::web::detail::middleware_base {                        \
public:                                                                       \
    void handle(                                                              \
        ::mindstack::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED,   \
        ::mindstack::web::detail::middleware_base::next_func_type next        \
            MINDSTACK_WEB_DETAIL_UNUSED) override;                            \
};                                                                            \
inline void name::handle(                                                     \
    ::mindstack::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED,       \
    ::mindstack::web::detail::middleware_base::next_func_type next            \
        MINDSTACK_WEB_DETAIL_UNUSED)

#define MINDSTACK_WEB_ROUTE_MIDDLEWARE(name)                                  \
    (std::make_shared<name>())

#define MINDSTACK_WEB_MIDDLEWARE_USE(name, ...)                               \
namespace {                                                                   \
int mindstack_web_middleware_use_##name MINDSTACK_WEB_DETAIL_UNUSED =         \
    ::mindstack::web::detail::manager::instance().use(                        \
        std::make_shared<name>(), ##__VA_ARGS__);                             \
}

/*****************************************************************
 * service
 *****************************************************************/

#define MINDSTACK_WEB_SERVICE_DEFINE(name)                                    \
class name :                                                                  \
    public ::mindstack::web::detail::service_base<name>

#define MINDSTACK_WEB_SERVICE_HANDLER(name, ...)                              \
    void name(                                                                \
        ::mindstack::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED,   \
        ##__VA_ARGS__)

#define MINDSTACK_WEB_SERVICE_REGISTER(type)                                  \
namespace {                                                                   \
int mindstack_web_service_register_##type MINDSTACK_WEB_DETAIL_UNUSED =       \
    ::mindstack::web::detail::manager::instance().register_service<type>(     \
        std::make_shared<type>());                                            \
}

#define MINDSTACK_WEB_SERVICE_GET(type)                                       \
    (::mindstack::web::detail::manager::instance().get_service<type>())

/*****************************************************************
 * helper
 *****************************************************************/

#define MINDSTACK_WEB_HELPER_DEFINE(name)                                     \
class name :                                                                  \
    public ::mindstack::web::detail::helper_base<name>

#define MINDSTACK_WEB_HELPER_HANDLER(name, ...)                               \
    void name(                                                                \
        ::mindstack::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED,   \
        ##__VA_ARGS__)

#define MINDSTACK_WEB_HELPER_REGISTER(type)                                   \
namespace {                                                                   \
int mindstack_web_helper_register_##type MINDSTACK_WEB_DETAIL_UNUSED =        \
    ::mindstack::web::detail::manager::instance().register_helper<type>(      \
        std::make_shared<type>());                                            \
}

#define MINDSTACK_WEB_HELPER_GET(type)                                        \
    (::mindstack::web::detail::manager::instance().get_helper<type>())

}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_WEB_HPP_
