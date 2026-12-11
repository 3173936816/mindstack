#ifndef __MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP__

#include <cstddef>
#include <functional>
#include <iterator>
#include <list>
#include <memory>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/web/detail/component.hpp"
#include "mindstack/core/web/detail/router.hpp"
#include "mindstack/core/web/detail/timer_scheduler.hpp"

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
public:
    typedef timer_scheduler::task_type task_type;

private:
    friend application& fetch_app();

    application() {}

    ~application()
    {
        stop_schedule();
    }

public:
    void load_config_from_json(const json_type& json)
    {
        if ( !json.is_object() ) {
            throw std::runtime_error(
                "web::application::load_config_from_json : json is not object");
        }

        json_type::const_iterator iter = json.find("web");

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

    template <typename Service>
    void register_service(typename service_base<Service>::sptr_type ssptr)
    {
        if ( ssptr ) {
            services_[ssptr->get_id()] = std::move(ssptr);
        }
    }

    template <typename Service>
    typename service_base<Service>::sptr_type get_service() const
    {
        auto id = service_base<Service>::id();

        auto iter = services_.find(id);
        if ( iter != services_.end() ) {
            return std::static_pointer_cast<Service>(iter->second);
        }
        return 0;
    }

    template <typename Helper>
    void register_helper(typename helper_base<Helper>::sptr_type hsptr)
    {
        if ( hsptr ) {
            helpers_[hsptr->get_id()] = std::move(hsptr);
        }
    }

    template <typename Helper>
    typename helper_base<Helper>::sptr_type get_helper() const
    {
        auto id = helper_base<Helper>::id();

        auto iter = helpers_.find(id);
        if ( iter != helpers_.end() ) {
            return std::static_pointer_cast<Helper>(iter->second);
        }
        return 0;
    }

    application& use(middleware_base::sptr_type middleware)
    {
        if ( middleware ) {
            middlewares_.push_back(std::move(middleware));
        }

        return *this;
    }

    bool run(request_type& request, response_type& response) const
    {
        context ctx(request, response);

        bool matched = false;

        try {
            run_chain(ctx, middlewares_.begin(), [&ctx, &matched, this]() {
                matched = router_.route(ctx);

                if ( !matched ) {
                    ctx.set_status(status_type::not_found);
                    ctx.set_json_body(json_type{{"error", "not found"}});
                }
            });
        } catch ( const std::exception& ) {
            matched = false;
            ctx.set_status(status_type::internal_server_error);
            ctx.set_json_body(json_type{{"error", "internal server error"}});
        } catch ( ... ) {
            matched = false;
            ctx.set_status(status_type::internal_server_error);
            ctx.set_json_body(json_type{{"error", "internal server error"}});
        }

        return matched;
    }

    void add_schedule(long long delay_ms, task_type task)
    {
        timer_scheduler_.add_schedule(delay_ms, std::move(task));
    }

    void add_cron(const std::string& expression, task_type task)
    {
        timer_scheduler_.add_cron(expression, std::move(task));
    }

    void schedule()
    {
        timer_scheduler_.run();
    }

    void stop_schedule()
    {
        timer_scheduler_.stop();
    }

private:
    typedef middleware_base::next_func_type next_func_type;

    void run_chain(context& ctx,
        std::list<middleware_base::sptr_type>::const_iterator iter,
        const next_func_type& handler) const
    {
        if ( iter == middlewares_.end() ) {
            handler();
            return;
        }

        middleware_base::sptr_type middleware = *iter;

        middleware->handle(ctx, [this, &ctx, iter, &handler]() {
            run_chain(ctx, std::next(iter), handler);
        });
    }

private:
    typedef object_base::object_id object_id_type;
    typedef object_base::sptr_type object_sptr_type;

    typedef std::unordered_map<
        object_id_type,
        object_sptr_type,
        object_id_hash
    > object_map_type;

    json_type config_;
    router router_;
    object_map_type services_;
    object_map_type helpers_;
    std::list<middleware_base::sptr_type> middlewares_;
    timer_scheduler timer_scheduler_;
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

#endif  // __MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP__
