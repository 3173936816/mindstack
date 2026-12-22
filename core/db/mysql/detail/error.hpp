#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_ERROR_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_ERROR_HPP_

#include <string>
#include <utility>
#include <stdexcept>

namespace mindstack
{
namespace core
{
namespace db
{
namespace mysql
{
namespace detail
{

class db_error :
    public std::runtime_error
{
public:
    explicit db_error(std::string message,
        unsigned int code = 0,
        std::string sqlstate = std::string()) :
        std::runtime_error(std::move(message)),
        code_(code),
        sqlstate_(std::move(sqlstate)) {}

    unsigned int get_code() const
    {
        return code_;
    }

    const std::string& get_sqlstate() const
    {
        return sqlstate_;
    }

private:
    unsigned int code_;
    std::string sqlstate_;
};

inline db_error make_db_error(std::string context,
    unsigned int code, const char* message, const char* sqlstate)
{
    std::string text = std::move(context);

    text += " : ";
    text += message ? message : "unknown error";
    text += " (code=";
    text += std::to_string(code);
    text += ", sqlstate=";
    text += sqlstate ? sqlstate : "";
    text += ")";

    return db_error(std::move(text), code,
        std::string(sqlstate ? sqlstate : ""));
}

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_ERROR_HPP_
