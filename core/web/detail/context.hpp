#ifndef __MINDSTACK_CORE_WEB_DETAIL_CONTEXT_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_CONTEXT_HPP__

#include <cstddef>
#include <cstring>
#include <exception>
#include <memory>
#include <string>
#include <utility>

#include <nlohmann/json-schema.hpp>

#include "mindstack/core/json.hpp"
#include "mindstack/core/noncopyable.hpp"
#include "mindstack/core/types.hpp"
#include "mindstack/core/web/detail/url.hpp"
#include "mindstack/core/web/detail/template_render.hpp"

namespace mindstack
{
namespace core
{
namespace web
{
namespace detail
{

class validation_error_handler :
    public nlohmann::json_schema::basic_error_handler
{
public:
    void error(const nlohmann::json::json_pointer& ptr,
        const nlohmann::json& instance,
        const std::string& message) override
    {
        nlohmann::json_schema::basic_error_handler::error(
            ptr, instance, message);

        if ( message_.empty() ) {
            message_ = message;
        }
    }

    const std::string& message() const
    {
        return message_;
    }

private:
    std::string message_;
};

class context :
    private noncopyable
{
public:
    context(request_type& request, response_type& response) :
        body_(json_type::object()), body_parsed_(false),
        request_(request), response_(response)
    {
        response_.set_version(request_.get_version());

        const std::string& target = request_.get_target();
        path_ = parse_path(target);
        query_ = parse_query(target);
        params_ = json_type::object();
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

    const json_type& get_body() const
    {
        if ( body_parsed_ ) {
            return body_;
        }

        body_parsed_ = true;

        const buffer_type& buffer = request_.body_container();
        std::string raw(
            static_cast<const char*>(buffer.data()), buffer.size());

        if ( raw.empty() ) {
            return body_;
        }

        std::string content_type;
        auto iter = request_.get_field("Content-Type");

        if ( iter != request_.field_end() ) {
            content_type = lowercase(iter->second);
        }

        if ( starts_with(content_type,
                "application/x-www-form-urlencoded") ) {
            parse_form_encoded(raw, body_);
            return body_;
        }

        if ( !json_cast(raw, body_) || !body_.is_object() ) {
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
        buffer_type& buffer = response_.body_container();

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
    mutable json_type body_;
    mutable bool body_parsed_;
    std::string path_;
    request_type& request_;
    response_type& response_;
};

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_CONTEXT_HPP__
