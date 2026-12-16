#ifndef __MINDSTACK_CORE_WEB_DETAIL_STATIC_FILE_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_STATIC_FILE_HPP__

#include <string>

#include "mindstack/core/json.hpp"
#include "mindstack/core/web/detail/context.hpp"
#include "mindstack/core/web/detail/file.hpp"
#include "mindstack/core/web/detail/url.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

inline bool resolve_static_file(const json_type& config,
    const std::string& path, std::string& file)
{
    auto iter = config.find("static_path_prefix");

    if ( iter == config.end() || !iter->is_string() ) {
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

inline bool serve_static_file(context& ctx, const json_type& config)
{
    std::string file;

    if ( !resolve_static_file(config, ctx.get_path(), file) ) {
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

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_STATIC_FILE_HPP__
