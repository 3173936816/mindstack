#ifndef _MINDSTACK_CORE_WEB_DETAIL_FILE_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_FILE_HPP_

#include <string>
#include <fstream>
#include <iterator>

#include "mindstack/core/json.hpp"
#include "mindstack/core/http/http.hpp"
#include "mindstack/core/utils/string.hpp"
#include "mindstack/core/utils/path.hpp"
#include "mindstack/core/web/detail/config.hpp"
#include "mindstack/core/web/detail/context.hpp"

namespace mindstack
{
namespace web
{
namespace detail
{

inline bool read_file(const std::string& path, std::string& out)
{
    std::ifstream stream(path.c_str(), std::ios::binary);

    if ( !stream ) {
        return false;
    }

    out.assign(
        ( std::istreambuf_iterator<char>(stream) ),
        std::istreambuf_iterator<char>());

    return true;
}

inline std::string mime_type(const std::string& path)
{
    std::size_t dot = path.find_last_of('.');

    if ( dot == std::string::npos ) {
        return "application/octet-stream";
    }

    std::string ext = utils::lowercase(path.substr(dot + 1));

    if ( ext == "html" || ext == "htm" ) {
        return "text/html; charset=utf-8";
    }

    if ( ext == "css" ) {
        return "text/css; charset=utf-8";
    }

    if ( ext == "js" ) {
        return "application/javascript; charset=utf-8";
    }

    if ( ext == "json" ) {
        return "application/json; charset=utf-8";
    }

    if ( ext == "txt" ) {
        return "text/plain; charset=utf-8";
    }

    if ( ext == "svg" ) {
        return "image/svg+xml";
    }

    if ( ext == "png" ) {
        return "image/png";
    }

    if ( ext == "jpg" || ext == "jpeg" ) {
        return "image/jpeg";
    }

    if ( ext == "gif" ) {
        return "image/gif";
    }

    if ( ext == "ico" ) {
        return "image/x-icon";
    }

    if ( ext == "woff" ) {
        return "font/woff";
    }

    if ( ext == "woff2" ) {
        return "font/woff2";
    }

    return "application/octet-stream";
}

inline bool resolve_static_file(const config& cfg,
    const std::string& path, std::string& file)
{
    if ( cfg.static_path_.empty() ) {
        return false;
    }

    std::string relative = path;

    while ( !relative.empty() && relative[0] == '/' ) {
        relative.erase(0, 1);
    }

    relative = http::url_decode(relative, false);

    if ( relative.empty()
        || relative[relative.size() - 1] == '/' ) {
        relative += "index.html";
    }

    if ( !utils::is_safe_relative_path(relative) ) {
        return false;
    }

    file = cfg.static_path_ + "/" + relative;
    return true;
}

inline bool serve_static_file(context& ctx, const config& cfg)
{
    std::string file;

    if ( !resolve_static_file(cfg, ctx.get_path(), file) ) {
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

inline void write_not_found_page(context& ctx, const config& cfg)
{
    ctx.set_status(http::status_type::not_found);

    if ( !cfg.not_found_page_.empty() ) {
        std::string content;

        if ( read_file(cfg.not_found_page_, content) ) {
            ctx.set_content_type("text/html; charset=utf-8");
            ctx.set_body(content);
            return;
        }
    }

    ctx.set_json_body(json_type{{"error", "not found"}});
}

}   // namespace detail
}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_FILE_HPP_
