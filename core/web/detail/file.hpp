#ifndef __MINDSTACK_CORE_WEB_DETAIL_FILE_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_FILE_HPP__

#include <fstream>
#include <iterator>
#include <string>

#include "mindstack/core/web/detail/url.hpp"

namespace mindstack
{
namespace core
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

inline bool is_safe_relative_path(const std::string& path)
{
    if ( path.empty() || path[0] == '/' ) {
        return false;
    }

    std::string::size_type begin = 0;

    while ( begin <= path.size() ) {
        std::string::size_type end = path.find('/', begin);

        if ( end == std::string::npos ) {
            end = path.size();
        }

        if ( path.substr(begin, end - begin) == ".." ) {
            return false;
        }

        begin = end + 1;
    }

    return true;
}

inline std::string mime_type(const std::string& path)
{
    const std::string::size_type dot = path.find_last_of('.');

    if ( dot == std::string::npos ) {
        return "application/octet-stream";
    }

    const std::string ext = lowercase(path.substr(dot + 1));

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

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_FILE_HPP__
