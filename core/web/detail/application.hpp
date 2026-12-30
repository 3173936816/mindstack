#ifndef _MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP_

#include <list>
#include <memory>
#include <string>
#include <utility>
#include <stdexcept>
#include <functional>
#include <unordered_map>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/http/http.hpp"
#include "mindstack/core/web/detail/context.hpp"
#include "mindstack/core/web/detail/config.hpp"
#include "mindstack/core/web/detail/file.hpp"
#include "mindstack/core/web/detail/component.hpp"
#include "mindstack/core/web/detail/object_registry.hpp"
#include "mindstack/core/web/detail/radix_router.hpp"

namespace mindstack
{
namespace web
{
namespace detail
{

class application :
    private noncopyable
{
private:
    struct middleware_entry
    {
        int order_;
        middleware_base::sptr_type middleware_;
    };

private:
    application() {}

public:
    static application& instance()
    {
        static application m;
        return m;
    }

    void load_from_json(const json_type& jconfig)
    {
        std::string reason;

        if ( !load_config_from_json(jconfig, config_, reason) ) {
            throw std::runtime_error(reason);
        }
    }

    const config& get_config() const
    {
        return config_;
    }

    radix_router& get_router()
    {
        return router_;
    }

    const radix_router& get_router() const
    {
        return router_;
    }

    template <typename Service>
    int register_service(typename Service::sptr_type service)
    {
        if ( !service ) {
            return -1;
        }

        services_[service->get_id()] = std::move(service);
        return 0;
    }

    template <typename Service>
    typename Service::sptr_type get_service() const
    {
        auto iter = services_.find(object_registry<Service>::id());

        if ( iter == services_.end() ) {
            return typename Service::sptr_type();
        }

        return std::static_pointer_cast<Service>(iter->second);
    }

    template <typename Helper>
    int register_helper(typename Helper::sptr_type helper)
    {
        if ( !helper ) {
            return -1;
        }

        helpers_[helper->get_id()] = std::move(helper);
        return 0;
    }

    template <typename Helper>
    typename Helper::sptr_type get_helper() const
    {
        auto iter = helpers_.find(object_registry<Helper>::id());

        if ( iter == helpers_.end() ) {
            return typename Helper::sptr_type();
        }

        return std::static_pointer_cast<Helper>(iter->second);
    }

    int use(middleware_base::sptr_type middleware, int order = 0)
    {
        if ( !middleware ) {
            return -1;
        }

        middleware_entry entry;
        entry.order_ = order;
        entry.middleware_ = std::move(middleware);

        auto iter = middlewares_.begin();

        while ( iter != middlewares_.end() && iter->order_ <= order ) {
            ++iter;
        }

        middlewares_.insert(iter, std::move(entry));
        return 0;
    }

    bool run_route(http::request_type& request, http::response_type& response) const
    {
        context ctx(request, response);
        bool matched = false;

        try {
            middleware_base::next_func_type handler = std::bind(
                &application::dispatch, this, std::ref(ctx), std::ref(matched));

            run_middlewares(ctx, middlewares_.begin(), handler);
        } catch ( const std::exception& ) {
            matched = false;
            ctx.set_status(http::status_type::internal_server_error);
            ctx.set_json_body(json_type{
                {"error", "internal server error"}
            });
        } catch ( ... ) {
            matched = false;
            ctx.set_status(http::status_type::internal_server_error);
            ctx.set_json_body(json_type{
                {"error", "internal server error"}
            });
        }

        return matched;
    }

private:
    void dispatch(context& ctx, bool& matched) const
    {
        matched = router_.route(ctx);

        if ( matched ) {
            return;
        }

        if ( serve_static_file(ctx, config_) ) {
            return;
        }

        write_not_found_page(ctx, config_);
    }

    void run_middlewares(context& ctx,
        std::list<middleware_entry>::const_iterator iter,
        const middleware_base::next_func_type& handler) const
    {
        if ( iter == middlewares_.end() ) {
            handler();
            return;
        }

        middleware_base::sptr_type middleware = iter->middleware_;

        middleware->handle(ctx, [this, &ctx, iter, &handler]() {
            run_middlewares(ctx, std::next(iter), handler);
        });
    }

private:
    typedef std::unordered_map<
        object_base::id_type,
        object_base::sptr_type
    > object_map_type;

    config config_;

    radix_router router_;
    object_map_type services_;
    object_map_type helpers_;
    std::list<middleware_entry> middlewares_;
};

}   // namespace detail
}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP_
