#ifndef _MINDSTACK_CORE_WEB_DETAIL_CONTEXT_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_CONTEXT_HPP_

#include <memory>
#include <string>
#include <cstddef>
#include <cstring>
#include <utility>
#include <exception>

#include <nlohmann/json-schema.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/http.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/util/json.hpp"
#include "mindstack/core/util/string.hpp"
#include "mindstack/core/web/detail/url.hpp"
#include "mindstack/core/web/detail/cookie.hpp"
#include "mindstack/core/web/detail/template_render.hpp"
#include "mindstack/core/web/detail/validation_error_handler.hpp"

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
    context(request_type& request, response_type& response) :
        request_(request), response_(response),
        body_(json_type::object()), body_parsed_(false),
        cookies_(json_type::object()), cookies_parsed_(false)
    {
        response_.set_version(request_.get_version());

        const std::string& target = request_.get_target();
        path_ = parse_path(target);
        parse_query(target, query_);
        params_ = json_type::object();
        extend_ = json_type::object();
    }

    bool validate(const json_type& rule)
    {
        json_type input = json_type::object();
        merge_object(input, params_);
        merge_object(input, query_);
        merge_object(input, get_body());

        try {
            nlohmann::json_schema::json_validator validator;
            validator.set_root_schema(rule);

            validation_error_handler errors;
            validator.validate(input, errors);

            if ( !errors ) {
                return true;
            }

            set_status(status_type::bad_request);
            set_json_body(json_type{
                {"error", "invalid request"},
                {"detail", errors.message()}
            });

            return false;
        } catch ( const std::exception& e ) {
            set_status(status_type::internal_server_error);
            set_json_body(json_type{
                {"error", "invalid schema"},
                {"detail", e.what()}
            });

            return false;
        }
    }

    const request_type& get_request() const
    {
        return request_;
    }

    response_type& get_response()
    {
        return response_;
    }

    const response_type& get_response() const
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

    const json_type& get_cookies() const
    {
        if ( cookies_parsed_ ) {
            return cookies_;
        }

        cookies_parsed_ = true;

        auto iter = request_.get_field("Cookie");

        if ( iter != request_.field_end() ) {
            parse_cookies(iter->second, cookies_);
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
        std::string raw(
            static_cast<const char*>(buffer.data()), buffer.size());

        if ( raw.empty() ) {
            return body_;
        }

        std::string content_type;
        auto iter = request_.get_field("Content-Type");

        if ( iter != request_.field_end() ) {
            content_type = util::lowercase(iter->second);
        }

        if ( util::starts_with(content_type,
                "application/x-www-form-urlencoded") ) {
            parse_form_encoded(raw, body_);
            return body_;
        }

        if ( !util::json_cast(raw, body_) || !body_.is_object() ) {
            body_ = json_type::object();
        }

        return body_;
    }

    void set_status(status_type s)
    {
        response_.set_status(s);
    }

    void set_content_type(const std::string& type)
    {
        response_.remove_fields("Content-Type");
        response_.set_field("Content-Type", type);
    }

    void set_body(const std::string& body)
    {
        lcy::bytra::flat_buffer& buffer = response_.body_container();

        buffer.clear();

        if ( !body.empty() ) {
            auto view = buffer.prepare(body.size());
            std::memcpy(view.data(), body.data(), body.size());
            buffer.commit(body.size());
        }

        response_.remove_fields("Content-Length");
        response_.set_field("Content-Length", std::to_string(body.size()));
    }

    void set_json_body(const json_type& json)
    {
        set_content_type("application/json; charset=utf-8");
        set_body(json.dump());
    }

    void render(const std::string& file,
        const json_type& json = json_type::object())
    {
        render_file("app/view/" + file, json);
    }

    void render_file(const std::string& path,
        const json_type& json = json_type::object())
    {
        set_content_type("text/html; charset=utf-8");
        set_body(render_template(path, json));
    }

private:
    friend class router;

    void set_params(json_type params)
    {
        params_ = std::move(params);
    }

    void merge_object(json_type& dst, const json_type& src) const
    {
        if ( !src.is_object() ) {
            return;
        }

        for ( auto iter = src.begin(); iter != src.end(); ++iter ) {
            dst[iter.key()] = iter.value();
        }
    }

private:
    json_type query_;
    json_type params_;
    json_type extend_;
    std::string path_;
    request_type& request_;
    response_type& response_;

    mutable json_type body_;
    mutable bool body_parsed_;
    mutable json_type cookies_;
    mutable bool cookies_parsed_;
};

}   // namespace detail
}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_CONTEXT_HPP_
