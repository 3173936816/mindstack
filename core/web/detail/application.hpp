#ifndef _MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP_

#include <list>
#include <memory>
#include <string>
#include <utility>
#include <iterator>
#include <stdexcept>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/web/detail/file.hpp"
#include "mindstack/core/web/detail/router.hpp"
#include "mindstack/core/web/detail/component.hpp"
#include "mindstack/core/web/detail/object_repository.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

class application :
    private noncopyable
{
private:
    friend application& fetch_app();
    application() {}

public:
    void load_config_from_json(const json_type& json)
    {
        if ( !json.is_object() ) {
            throw std::runtime_error(
                "web::application::load_config_from_json : json is not object");
        }

        auto iter = json.find("web");

        if ( iter == json.end() ) {
            throw std::runtime_error(
                "web::application::load_config_from_json : missing 'web' object");
        }

        if ( !iter->is_object() ) {
            throw std::runtime_error(
                "web::application::load_config_from_json : 'web' must be an object");
        }

        config_ = *iter;
    }

    const json_type& get_config() const
    {
        return config_;
    }

    router& get_router()
    {
        return router_;
    }

    const router& get_router() const
    {
        return router_;
    }

    template <typename Service>
    void register_service(typename service_base<Service>::sptr_type ssptr)
    {
        services_.add(std::move(ssptr));
    }

    template <typename Service>
    typename service_base<Service>::sptr_type get_service() const
    {
        return services_.get<Service>();
    }

    template <typename Helper>
    void register_helper(typename helper_base<Helper>::sptr_type hsptr)
    {
        helpers_.add(std::move(hsptr));
    }

    template <typename Helper>
    typename helper_base<Helper>::sptr_type get_helper() const
    {
        return helpers_.get<Helper>();
    }

    application& use(middleware_base::sptr_type middleware)
    {
        if ( middleware ) {
            middlewares_.push_back(std::move(middleware));
        }

        return *this;
    }

    bool run_route(request_type& request, response_type& response) const
    {
        context ctx(request, response);

        bool matched = false;

        try {
            run_middlewares(ctx, middlewares_.begin(),
                [&ctx, &matched, this]() {
                matched = router_.route(ctx);

                if ( matched ) {
                    return;
                }

                if ( serve_static_file(ctx, config_) ) {
                    return;
                }

                write_not_found_page(ctx, config_);
            });
        } catch ( ... ) {
            matched = false;
            ctx.set_status(status_type::internal_server_error);
            ctx.set_json_body(json_type{{"error", "internal server error"}});
        }

        return matched;
    }

private:
    typedef middleware_base::next_func_type next_func_type;

    void run_middlewares(context& ctx,
        std::list<middleware_base::sptr_type>::const_iterator iter,
        const next_func_type& handler) const
    {
        if ( iter == middlewares_.end() ) {
            handler();
            return;
        }

        middleware_base::sptr_type middleware = *iter;

        middleware->handle(ctx, [this, &ctx, iter, &handler]() mutable {
            run_middlewares(ctx, ++iter, handler);
        });
    }

private:
    json_type config_;
    router router_;
    object_repository services_;
    object_repository helpers_;
    std::list<middleware_base::sptr_type> middlewares_;
};

inline application& fetch_app()
{
    static application m;
    return m;
}

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP_
