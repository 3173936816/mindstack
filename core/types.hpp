#ifndef _MINDSTACK_CORE_TYPES_HPP_
#define _MINDSTACK_CORE_TYPES_HPP_

#include <lcy/bytra/http/http.hpp>
#include <lcy/bytra/flat_buffer.hpp>

namespace mindstack
{
namespace core
{

typedef lcy::bytra::http::method method_type;
typedef lcy::bytra::http::status status_type;
typedef lcy::bytra::http::version version_type;

typedef lcy::bytra::http::request<
    lcy::bytra::flat_buffer
> request_type;

typedef lcy::bytra::http::response<
    lcy::bytra::flat_buffer
> response_type;

}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_TYPES_HPP_
