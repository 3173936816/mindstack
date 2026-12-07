#ifndef __MINDSTACK_CORE_LOG_DETAIL_LEVEL_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_LEVEL_HPP__

#include <string>

namespace mindstack
{
namespace core
{
namespace log
{
namespace detail
{

#define MINDSTACK_LOG_LEVEL_MAP(XX) \
    XX(trace, 0, TRACE)             \
    XX(debug, 1, DEBUG)             \
    XX(info,  2, INFO)              \
    XX(warn,  3, WARN)              \
    XX(error, 4, ERROR)             \
    XX(fatal, 5, FATAL)             \


enum level
{
#define XX(xx_name, xx_num, xx_text)    \
        xx_name = xx_num,
    MINDSTACK_LOG_LEVEL_MAP(XX)
#undef XX
};

inline std::string level_to_string(level lv, const std::string& default_value = "")
{
    switch ( lv ) {
    #define XX(xx_name, xx_num, xx_text)    \
            case level::xx_name : { return #xx_text; }
        MINDSTACK_LOG_LEVEL_MAP(XX)
    #undef XX
        default : {
            return default_value;
        }
    }
}

inline bool level_from_string(const std::string& s, level& outlv)
{
#define XX(xx_name, xx_num, xx_text)    \
        if ( s == #xx_text ) { outlv = level::xx_name; return true; }
    MINDSTACK_LOG_LEVEL_MAP(XX)
#undef XX

#define XX(xx_name, xx_num, xx_text)    \
        if ( s == #xx_name ) { outlv = level::xx_name; return true; }
    MINDSTACK_LOG_LEVEL_MAP(XX)
#undef XX
    return false;
}

}   // namespace detail
}   // namespace log
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_LOG_DETAIL_LEVEL_HPP__