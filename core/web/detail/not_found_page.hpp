#ifndef __MINDSTACK_CORE_WEB_DETAIL_NOT_FOUND_PAGE_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_NOT_FOUND_PAGE_HPP__

#include <string>

#include "mindstack/core/json.hpp"
#include "mindstack/core/web/detail/context.hpp"
#include "mindstack/core/web/detail/file.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

inline void write_not_found_page(context& ctx, const json_type& config)
{
    ctx.set_status(status_type::not_found);

    auto iter = config.find("not_found_page");

    if ( iter != config.end() && iter->is_string() ) {
        std::string content;

        if ( read_file(iter->get<std::string>(), content) ) {
            ctx.set_content_type("text/html; charset=utf-8");
            ctx.set_body(content);
            return;
        }
    }

    ctx.set_json_body(json_type{{"error", "not found"}});
}

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_NOT_FOUND_PAGE_HPP__
