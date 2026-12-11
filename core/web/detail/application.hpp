#ifndef __MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_APPLICATION_HPP__

#include <iterator>
#include <list>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/web/detail/component.hpp"
#include "mindstack/core/web/detail/file.hpp"
#include "mindstack/core/web/detail/object_repository.hpp"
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

                if ( serve_static_file(ctx) ) {
                    return;
                }

                write_not_found(ctx);
            });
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

    bool schedule_enabled() const
    {
        auto iter = config_.find("schedule_enable");

        if ( iter == config_.end() || !iter->is_boolean() ) {
            return true;
        }

        return iter->get<bool>();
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

    bool resolve_static_file(const std::string& path, std::string& file) const
    {
        auto iter = config_.find("static_path_prefix");

        if ( iter == config_.end() || !iter->is_string() ) {
            return false;
        }

        std::string root = iter->get<std::string>();

        if ( root.empty() ) {
            return false;
        }

        std::string relative = path;

        while ( !relative.empty() && relative[0] == '/' ) {
            relative.erase(0, 1);
        }

        relative = url_decode(relative, false);

        if ( relative.empty() || relative[relative.size() - 1] == '/' ) {
            relative += "index.html";
        }

        if ( !is_safe_relative_path(relative) ) {
            return false;
        }

        file = root + "/" + relative;
        return true;
    }

    bool serve_static_file(context& ctx) const
    {
        std::string file;

        if ( !resolve_static_file(ctx.get_path(), file) ) {
            return false;
        }

        std::string content;

        if ( !read_file(file, content) ) {
            return false;
        }

        ctx.set_content_type(mime_type(file));
        ctx.set_body(content);
        return true;
    }

    void write_not_found(context& ctx) const
    {
        ctx.set_status(status_type::not_found);

        auto iter = config_.find("not_found_page");

        if ( iter != config_.end() && iter->is_string() ) {
            std::string content;

            if ( read_file(iter->get<std::string>(), content) ) {
                ctx.set_content_type("text/html; charset=utf-8");
                ctx.set_body(content);
                return;
            }
        }

        ctx.set_json_body(json_type{{"error", "not found"}});
    }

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
