#ifndef __MINDSTACK_CORE_WEB_DETAIL_ROUTER_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_ROUTER_HPP__

#include <cstddef>
#include <functional>
#include <iterator>
#include <list>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/web/detail/component.hpp"
#include "mindstack/core/web/detail/context.hpp"
#include "mindstack/core/web/detail/route_pattern.hpp"
#include "mindstack/core/types.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

class router :
    private noncopyable
{
public:
    typedef std::function<
        void (
            context& ctx
        )
    > handler_func_type;

private:
    struct route_entry
    {
        std::string pattern_;
        handler_func_type handler_;
        std::list<middleware_base::sptr_type> middlewares_;
    };

    struct method_hash
    {
        std::size_t operator()(method_type method) const
        {
            return std::hash<int>()(static_cast<int>(method));
        }
    };

    typedef std::unordered_map<
        std::string,
        route_entry
    > path_map_type;

    typedef std::unordered_map<
        method_type,
        path_map_type,
        method_hash
    > method_map_type;

    typedef std::unordered_map<
        method_type,
        std::vector<route_entry>,
        method_hash
    > dynamic_map_type;

public:
    template <typename... MiddlewareTypes>
    void add(method_type method, const std::string& path,
        handler_func_type handler)
    {
        route_entry entry;
        entry.pattern_ = normalize_path(path);
        entry.handler_ = std::move(handler);
        entry.middlewares_ = {
            std::make_shared<MiddlewareTypes>()...
        };

        if ( is_dynamic_pattern(entry.pattern_) ) {
            std::vector<route_entry>& entries = dynamic_routes_[method];

            for ( std::size_t i = 0; i < entries.size(); ++i ) {
                if ( entries[i].pattern_ == entry.pattern_ ) {
                    entries[i] = std::move(entry);
                    return;
                }
            }

            entries.push_back(std::move(entry));
        } else {
            static_routes_[method][entry.pattern_] = std::move(entry);
        }
    }

    bool route(context& ctx) const
    {
        const method_type method = ctx.get_request().get_method();
        const std::string path = normalize_path(ctx.path_);

        json_type params = json_type::object();
        const route_entry* entry = find_static(method, path);

        if ( entry == 0 ) {
            entry = find_dynamic(method, path, params);
        }

        if ( entry == 0 ) {
            return false;
        }

        ctx.set_params(std::move(params));

        run_chain(ctx, entry->middlewares_.begin(),
            entry->middlewares_.end(), entry->handler_);

        return true;
    }

private:
    const route_entry* find_static(method_type method,
        const std::string& path) const
    {
        const method_map_type::const_iterator method_iter =
            static_routes_.find(method);

        if ( method_iter == static_routes_.end() ) {
            return 0;
        }

        const path_map_type::const_iterator entry_iter =
            method_iter->second.find(path);

        if ( entry_iter == method_iter->second.end() ) {
            return 0;
        }

        return &entry_iter->second;
    }

    const route_entry* find_dynamic(method_type method,
        const std::string& path, json_type& params) const
    {
        const dynamic_map_type::const_iterator method_iter =
            dynamic_routes_.find(method);

        if ( method_iter == dynamic_routes_.end() ) {
            return 0;
        }

        const std::vector<route_entry>& entries = method_iter->second;

        for ( std::size_t i = 0; i < entries.size(); ++i ) {
            params = json_type::object();

            if ( match_pattern(entries[i].pattern_,
                    path, params) ) {
                return &entries[i];
            }
        }

        return 0;
    }

    static void run_chain(context& ctx,
        std::list<middleware_base::sptr_type>::const_iterator iter,
        const std::list<middleware_base::sptr_type>::const_iterator& end,
        const handler_func_type& handler)
    {
        if ( iter == end ) {
            handler(ctx);
            return;
        }

        middleware_base::sptr_type middleware = *iter;

        middleware->handle(ctx, [&ctx, iter, &end, &handler]() {
            run_chain(ctx, std::next(iter), end, handler);
        });
    }

private:
    method_map_type static_routes_;
    dynamic_map_type dynamic_routes_;
};

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_ROUTER_HPP__
