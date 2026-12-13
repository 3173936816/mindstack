#ifndef __MINDSTACK_APP_HELPER_FORMATTER_HPP__
#define __MINDSTACK_APP_HELPER_FORMATTER_HPP__

#include <lcy/bytra/http/http.hpp>

#include "mindstack/core/types.hpp"
#include "mindstack/core/web/web.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_DEFINE_HELPER(formatter_helper)
{
public:
    typedef mindstack::core::method_type method_type;
    typedef mindstack::core::status_type status_type;
    typedef mindstack::core::version_type version_type;

public:
    std::string http_method_to_string(method_type method)
    {
        return lcy::bytra::http::method_to_string(method);
    }

    std::string http_version_to_string(version_type version)
    {
        return lcy::bytra::http::version_to_string(version);
    }

    std::string http_status_to_string(status_type status)
    {
        return lcy::bytra::http::status_to_string(status);
    }

    std::string http_status_to_reason(status_type status, std::string default_value = "")
    {
        return lcy::bytra::http::status_to_reason(status, default_value);
    }
};

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_HELPER_FORMATTER_HPP__