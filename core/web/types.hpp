#ifndef __MINDSTACK_CORE_WEB_TYPES_HPP__
#define __MINDSTACK_CORE_WEB_TYPES_HPP__

#include <lcy/bytra/http/http.hpp>
#include <lcy/bytra/flat_buffer.hpp>

namespace mindstack
{
namespace core
{
namespace web
{

typedef lcy::bytra::flat_buffer buffer_type;
typedef lcy::bytra::http::method method_type;
typedef lcy::bytra::http::status status_type;
typedef lcy::bytra::http::version version_type;

typedef lcy::bytra::http::request<buffer_type> request_type;
typedef lcy::bytra::http::response<buffer_type> response_type;

typedef lcy::bytra::http::request_parser<buffer_type> request_parser_type;
typedef lcy::bytra::http::response_parser<buffer_type> response_parser_type;

}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_TYPES_HPP__
