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
#include "mindstack/core/web/types.hpp"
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

class context :
    private noncopyable
{
public:
    context(request_type& request, response_type& response) :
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
        try {
            nlohmann::json_schema::json_validator validator;
            validator.set_root_schema(rule);

            nlohmann::json_schema::basic_error_handler errors;
            validator.validate(query_, errors);

            return !errors;
        } catch ( const std::exception& ) {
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

    void set_status(status_type s)
    {
        response_.set_status(s);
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
        response_.remove_fields("Content-Type");
        response_.set_field("Content-Type", "application/json; charset=utf-8");

        set_body(json.dump());
    }

    void render(const std::string& file, const json_type& json)
    {
        response_.remove_fields("Content-Type");
        response_.set_field("Content-Type", "text/html; charset=utf-8");

        set_body(render_template("app/view/" + file, json));
    }

private:
    friend class router;

    void set_params(json_type params)
    {
        params_ = std::move(params);
    }

private:
    json_type query_;
    json_type params_;
    std::string path_;
    request_type& request_;
    response_type& response_;
};

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_CONTEXT_HPP__
