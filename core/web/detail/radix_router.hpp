#ifndef _MINDSTACK_CORE_WEB_DETAIL_RADIX_ROUTER_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_RADIX_ROUTER_HPP_

#include <list>
#include <string>
#include <memory>
#include <vector>
#include <cstddef>
#include <utility>
#include <iterator>
#include <functional>
#include <unordered_map>
#include <initializer_list>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/http/http.hpp"
#include "mindstack/core/utils/path.hpp"
#include "mindstack/core/web/detail/context.hpp"
#include "mindstack/core/web/detail/component.hpp"

namespace mindstack
{
namespace web
{
namespace detail
{

class radix_router :
    private noncopyable
{
public:
    typedef std::function<
        void (
            context& ctx
        )
    > handler_func_type;

    typedef http::method_type method_type;

private:
    struct route_entry
    {
        std::string pattern_;
        handler_func_type handler_;
        std::list<std::shared_ptr<middleware_base> > middlewares_;
    };

    struct method_hash
    {
        std::size_t operator()(method_type method) const
        {
            return std::hash<int>()(static_cast<int>(method));
        }
    };

    typedef std::unordered_map<
        method_type,
        route_entry,
        method_hash
    > handler_map_type;

    struct node
    {
        std::unordered_map<
            std::string,
            std::unique_ptr<node>
        > children_;

        std::string param_name_;
        std::unique_ptr<node> param_child_;

        std::string wildcard_name_;
        std::unique_ptr<node> wildcard_child_;

        handler_map_type handlers_;
    };

public:
    int add_route(method_type method,
        const std::string& path, handler_func_type handler,
        std::initializer_list<std::shared_ptr<middleware_base> > middlewares = {})
    {
        std::string pattern = utils::normalize_path(path);

        route_entry entry;
        entry.pattern_ = pattern;
        entry.handler_ = std::move(handler);
        entry.middlewares_.assign(middlewares.begin(), middlewares.end());

        insert(method, pattern, std::move(entry));
        return 0;
    }

    bool route(context& ctx) const
    {
        method_type method = ctx.get_request().get_method();
        std::string path = utils::normalize_path(ctx.get_path());

        std::vector<std::string> parts;
        utils::split_path(path, parts);

        json_type params = json_type::object();
        const route_entry* entry =
            match_node(&root_, parts, 0, method, params);

        if ( !entry ) {
            return false;
        }

        ctx.set_params(std::move(params));

        run_middlewares(ctx, entry->middlewares_.begin(),
            entry->middlewares_.end(), entry->handler_);

        return true;
    }

private:
    void insert(method_type method, const std::string& path, route_entry entry)
    {
        std::vector<std::string> parts;
        utils::split_path(path, parts);

        node* current = &root_;

        for ( std::size_t i = 0; i < parts.size(); ++i ) {
            const std::string& part = parts[i];

            if ( !part.empty() && part[0] == ':' ) {
                if ( !current->param_child_ ) {
                    current->param_child_.reset(new node());
                    current->param_name_ = part.substr(1);
                }

                current = current->param_child_.get();
            } else if ( !part.empty() && part[0] == '*' ) {
                if ( !current->wildcard_child_ ) {
                    current->wildcard_child_.reset(new node());
                    current->wildcard_name_ = part.size() > 1
                        ? part.substr(1) : "path";
                }

                current = current->wildcard_child_.get();
                break;
            } else {
                std::unique_ptr<node>& child = current->children_[part];

                if ( !child ) {
                    child.reset(new node());
                }

                current = child.get();
            }
        }

        current->handlers_[method] = std::move(entry);
    }

    const route_entry* match_node(const node* current,
        const std::vector<std::string>& parts, std::size_t index,
        method_type method, json_type& params) const
    {
        if ( index == parts.size() ) {
            auto iter = current->handlers_.find(method);

            if ( iter != current->handlers_.end() ) {
                return &iter->second;
            }

            if ( current->wildcard_child_ ) {
                auto witer =
                    current->wildcard_child_->handlers_.find(method);

                if ( witer != current->wildcard_child_->handlers_.end() ) {
                    params[current->wildcard_name_] = std::string();
                    return &witer->second;
                }
            }

            return 0;
        }

        const std::string& part = parts[index];
        auto child_iter = current->children_.find(part);

        if ( child_iter != current->children_.end() ) {
            json_type saved = params;
            const route_entry* entry = match_node(
                child_iter->second.get(), parts, index + 1, method, params);

            if ( entry ) {
                return entry;
            }

            params = std::move(saved);
        }

        if ( current->param_child_ ) {
            json_type saved = params;
            params[current->param_name_] = http::url_decode(part, false);

            const route_entry* entry = match_node(
                current->param_child_.get(), parts, index + 1, method, params);

            if ( entry ) {
                return entry;
            }

            params = std::move(saved);
        }

        if ( current->wildcard_child_ ) {
            auto witer =
                current->wildcard_child_->handlers_.find(method);

            if ( witer != current->wildcard_child_->handlers_.end() ) {
                std::string rest;

                for ( std::size_t i = index; i < parts.size(); ++i ) {
                    if ( i != index ) {
                        rest.push_back('/');
                    }

                    rest += parts[i];
                }

                params[current->wildcard_name_] = http::url_decode(rest, false);

                return &witer->second;
            }
        }

        return 0;
    }

    void run_middlewares(context& ctx,
        std::list<std::shared_ptr<middleware_base> >::const_iterator iter,
        std::list<std::shared_ptr<middleware_base> >::const_iterator end,
        const handler_func_type& handler) const
    {
        if ( iter == end ) {
            handler(ctx);
            return;
        }

        std::shared_ptr<middleware_base> middleware = *iter;

        middleware->handle(ctx, [this, &ctx, &handler, iter, end]() {
            run_middlewares(ctx, std::next(iter), end, handler);
        });
    }

private:
    node root_;
};

}   // namespace detail
}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_RADIX_ROUTER_HPP_
