#ifndef _MINDSTACK_CORE_WEB_DETAIL_SCHEMA_HPP_
#define _MINDSTACK_CORE_WEB_DETAIL_SCHEMA_HPP_

#include <string>
#include <exception>

#include <nlohmann/json-schema.hpp>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace web
{
namespace detail
{

class schema_error_collector :
    public nlohmann::json_schema::basic_error_handler
{
public:
    void error(const nlohmann::json::json_pointer& ptr,
        const nlohmann::json& instance, const std::string& message) override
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

inline bool validate_schema(const json_type& rule,
    const json_type& data, std::string& reason)
{
    try {
        nlohmann::json_schema::json_validator validator;
        validator.set_root_schema(rule);

        schema_error_collector errors;
        validator.validate(data, errors);

        if ( !errors ) {
            return true;
        }

        reason = errors.message();
        return false;
    } catch ( const std::exception& e ) {
        reason = e.what();
        return false;
    } catch ( ... ) {
        reason = "schema validate unknown error";
        return false;
    }
}

}   // namespace detail
}   // namespace web
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_WEB_DETAIL_SCHEMA_HPP_
