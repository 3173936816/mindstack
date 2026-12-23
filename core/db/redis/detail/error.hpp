#ifndef _MINDSTACK_CORE_DB_REDIS_DETAIL_ERROR_HPP_
#define _MINDSTACK_CORE_DB_REDIS_DETAIL_ERROR_HPP_

#include <string>
#include <utility>
#include <stdexcept>

namespace mindstack
{
namespace core
{
namespace db
{
namespace redis
{
namespace detail
{

class db_error :
    public std::runtime_error
{
public:
    explicit db_error(std::string message, int code = 0) :
        std::runtime_error(std::move(message)), code_(code) {}

    int get_code() const
    {
        return code_;
    }

private:
    int code_;
};

inline void throw_db_error(std::string context,
    int code, const char* message)
{
    std::string text = std::move(context);

    text += " : ";
    text += message ? message : "unknown error";

    if ( code != 0 ) {
        text += " (code=";
        text += std::to_string(code);
        text += ")";
    }

    throw db_error(std::move(text), code);
}

}   // namespace detail
}   // namespace redis
}   // namespace db
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_REDIS_DETAIL_ERROR_HPP_
