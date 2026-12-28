#ifndef _MINDSTACK_CORE_HTTP_HTTP_HPP_
#define _MINDSTACK_CORE_HTTP_HTTP_HPP_

#include <lcy/bytra/http/http.hpp>
#include <lcy/bytra/flat_buffer.hpp>

namespace mindstack
{
namespace http
{

typedef lcy::bytra::http::method method_type;
typedef lcy::bytra::http::status status_type;

typedef lcy::bytra::http::request<
    lcy::bytra::flat_buffer
> request_type;

typedef lcy::bytra::http::response<
    lcy::bytra::flat_buffer
> response_type;

typedef lcy::bytra::http::request_parser<
    lcy::bytra::flat_buffer
> request_parser_type;

typedef lcy::bytra::http::response_parser<
    lcy::bytra::flat_buffer
> response_parser_type;

}   // namespace http
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_HTTP_HTTP_HPP_