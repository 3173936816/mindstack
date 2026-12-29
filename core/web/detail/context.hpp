#ifndef _MINDSTACK_CORE_WEB_DETAIL_CONTEXT_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_CONTEXT_HPP_

#include <string>
#include <utility>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/http/http.hpp"
#include "mindstack/core/web/detail/render.hpp"
#include "mindstack/core/web/detail/schema.hpp"

namespace mindstack
{
namespace web
{
namespace detail
{

class context :
    private noncopyable
{
public:
    context(http::request_type& request,
        http::response_type& response) :
        request_(request), response_(response),
        query_(json_type::object()),
        params_(json_type::object()),
        extend_(json_type::object()),
        body_(json_type::object()),
        body_parsed_(false),
        cookies_(json_type::object()),
        cookies_parsed_(false)
    {
        response_.set_version(request_.get_version());
        http::parse_url(request_.get_target(), path_, query_);
    }

    bool validate(const json_type& rule)
    {
        json_type input = json_type::object();
        merge_json_object(input, params_);
        merge_json_object(input, query_);
        merge_json_object(input, get_body());

        std::string reason;

        if ( validate_schema(rule, input, reason) ) {
            return true;
        }

        set_status(http::status_type::bad_request);
        set_json_body(json_type{
            {"error", "invalid request"},
            {"detail", reason}
        });

        return false;
    }

    const http::request_type& get_request() const
    {
        return request_;
    }

    http::response_type& get_response()
    {
        return response_;
    }

    const http::response_type& get_response() const
    {
        return response_;
    }

    const std::string& get_path() const
    {
        return path_;
    }

    const json_type& get_query() const
    {
        return query_;
    }

    const json_type& get_params() const
    {
        return params_;
    }

    void set_params(json_type params)
    {
        params_ = std::move(params);
    }

    const json_type& get_cookies() const
    {
        if ( !cookies_parsed_ ) {
            cookies_parsed_ = true;
            http::parse_cookies(request_, cookies_);
        }

        return cookies_;
    }

    std::string get_cookie(const std::string& name) const
    {
        const json_type& cookies = get_cookies();
        auto iter = cookies.find(name);

        if ( iter == cookies.end() || !iter->is_string() ) {
            return std::string();
        }

        return iter->get<std::string>();
    }

    json_type& get_extend()
    {
        return extend_;
    }

    const json_type& get_extend() const
    {
        return extend_;
    }

    const json_type& get_body() const
    {
        if ( body_parsed_ ) {
            return body_;
        }

        body_parsed_ = true;

        const lcy::bytra::flat_buffer& buffer = request_.body_container();
        std::string raw(static_cast<const char*>(buffer.data()), buffer.size());

        if ( raw.empty() ) {
            return body_;
        }

        std::string content_type;
        auto iter = request_.get_field("Content-Type");

        if ( iter != request_.field_end() ) {
            content_type = iter->second;
        }

        if ( content_type.find("application/x-www-form-urlencoded") != std::string::npos ) {
            http::parse_form_data(raw, body_);
            return body_;
        }

        if ( !json_cast(raw, body_) || !body_.is_object() ) {
            body_ = json_type::object();
        }

        return body_;
    }

    void set_status(http::status_type status)
    {
        response_.set_status(status);
    }

    void set_content_type(const std::string& type)
    {
        response_.remove_fields("Content-Type");
        response_.set_field("Content-Type", type);
    }

    void set_body(const std::string& body)
    {
        std::string content_type = "text/plain; charset=utf-8";
        auto iter = response_.get_field("Content-Type");

        if ( iter != response_.field_end() ) {
            content_type = iter->second;
        }

        http::set_response_body(response_, content_type, body);
    }

    void set_json_body(const json_type& json)
    {
        set_content_type("application/json; charset=utf-8");
        set_body(json.dump());
    }

    bool render(const std::string& file,
        const json_type& json = json_type::object())
    {
        return render_file("app/view/" + file, json);
    }

    bool render_file(const std::string& path,
        const json_type& json = json_type::object())
    {
        return detail::render(request_, response_, path, json);
    }

private:
    http::request_type& request_;
    http::response_type& response_;

    std::string path_;
    json_type query_;
    json_type params_;
    json_type extend_;

    // Local Cache Optimization
    mutable json_type body_;
    mutable bool body_parsed_;
    mutable json_type cookies_;
    mutable bool cookies_parsed_;
};

}   // namespace detail
}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_CONTEXT_HPP_
