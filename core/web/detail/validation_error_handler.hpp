#ifndef __MINDSTACK_CORE_WEB_DETAIL_VALIDATION_ERROR_HANDLER_HPP__
#define __MINDSTACK_CORE_WEB_DETAIL_VALIDATION_ERROR_HANDLER_HPP__

#include <string>

#include <nlohmann/json-schema.hpp>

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

}   // namespace detail
}   // namespace web
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_WEB_DETAIL_VALIDATION_ERROR_HANDLER_HPP__
