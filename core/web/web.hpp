#ifndef __MINDSTACK_CORE_WEB_WEB_HPP__
#define __MINDSTACK_CORE_WEB_WEB_HPP__

#include <memory>

#include "mindstack/core/types.hpp"
#include "mindstack/core/web/detail/context.hpp"
#include "mindstack/core/web/detail/component.hpp"
#include "mindstack/core/web/detail/router.hpp"
#include "mindstack/core/web/detail/application.hpp"
#include "mindstack/core/web/detail/url.hpp"
#include "mindstack/core/web/detail/route_pattern.hpp"
#include "mindstack/core/web/detail/template_render.hpp"
#include "mindstack/core/web/detail/validation_error_handler.hpp"

namespace mindstack
{
namespace core
{
namespace web
{

#if defined(__GNUC__) || defined(__clang__)
#define MINDSTACK_WEB_DETAIL_UNUSED __attribute__((unused))
#else
#define MINDSTACK_WEB_DETAIL_UNUSED
#endif

/*****************************************************************
 * application
 *****************************************************************/

#define MINDSTACK_WEB_APP() \
    (::mindstack::core::web::detail::fetch_app())

#define MINDSTACK_WEB_RUN_ROUTE(request, response) \
    (::mindstack::core::web::detail::fetch_app().run_route(request, response))

/*****************************************************************
 * controller
 *****************************************************************/

#define MINDSTACK_WEB_DEFINE_CONTROLLER(name) \
    class name

#define MINDSTACK_WEB_DEFINE_HANDLER(name) \
    static void name( \
        ::mindstack::core::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED)

#define MINDSTACK_WEB_REGISTER_CONTROLLER(type, method, path, handler, ...) \
    (::mindstack::core::web::detail::fetch_app().get_router().add_route<__VA_ARGS__>( \
        method, path, type::handler))

/*****************************************************************
 * middleware
 *****************************************************************/

#define MINDSTACK_WEB_DEFINE_MIDDLEWARE(name) \
    class name : public ::mindstack::core::web::detail::middleware_base \
    { \
    public: \
        void handle( \
            ::mindstack::core::web::detail::context& ctx, \
            ::mindstack::core::web::detail::middleware_base::next_func_type next) \
            override; \
    }; \
    inline void name::handle( \
        ::mindstack::core::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED, \
        ::mindstack::core::web::detail::middleware_base::next_func_type next \
            MINDSTACK_WEB_DETAIL_UNUSED)

#define MINDSTACK_WEB_USE(type) \
    (::mindstack::core::web::detail::fetch_app().use( \
        std::make_shared<type>()))

/*****************************************************************
 * service
 *****************************************************************/

#define MINDSTACK_WEB_DEFINE_SERVICE(name) \
    class name : public ::mindstack::core::web::detail::service_base<name>

#define MINDSTACK_WEB_DEFINE_SERVICE_FUNCTION(name, ...) \
    void name( \
        ::mindstack::core::web::detail::context& ctx MINDSTACK_WEB_DETAIL_UNUSED, \
        ##__VA_ARGS__)

#define MINDSTACK_WEB_REGISTER_SERVICE(type) \
    (::mindstack::core::web::detail::fetch_app().register_service<type>( \
        std::make_shared<type>()))

#define MINDSTACK_WEB_GET_SERVICE(type) \
    (::mindstack::core::web::detail::fetch_app().get_service<type>())

/*****************************************************************
 * helper
 *****************************************************************/

#define MINDSTACK_WEB_DEFINE_HELPER(name) \
    class name : public ::mindstack::core::web::detail::helper_base<name>

#define MINDSTACK_WEB_REGISTER_HELPER(type) \
    (::mindstack::core::web::detail::fetch_app().register_helper<type>( \
        std::make_shared<type>()))

#define MINDSTACK_WEB_GET_HELPER(type) \
    (::mindstack::core::web::detail::fetch_app().get_helper<type>())

/*****************************************************************
 * schedule
 *****************************************************************/

#define MINDSTACK_WEB_DEFINE_SCHEDULE(name) \
    class name : public ::mindstack::core::web::detail::schedule_base \
    { \
    public: \
        void operator()() override; \
    }; \
    inline void name::operator()()

#define MINDSTACK_WEB_REGISTER_SCHEDULE(delay_ms, task) \
    (::mindstack::core::web::detail::fetch_app().add_schedule(delay_ms, task()))

#define MINDSTACK_WEB_REGISTER_CRON(expression, task) \
    (::mindstack::core::web::detail::fetch_app().add_cron(expression, task()))

}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_WEB_HPP__
