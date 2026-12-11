#ifndef __MINDSTACK_CORE_VERSION_HPP__
#define __MINDSTACK_CORE_VERSION_HPP__

#define MINDSTACK_VERSION_MAJOR 0
#define MINDSTACK_VERSION_MINOR 1
#define MINDSTACK_VERSION_PATCH 0

#define MINDSTACK_VERSION_STRING "0.1.0"

namespace mindstack
{
namespace core
{

inline int version_major()
{
    return MINDSTACK_VERSION_MAJOR;
}

inline int version_minor()
{
    return MINDSTACK_VERSION_MINOR;
}

inline int version_patch()
{
    return MINDSTACK_VERSION_PATCH;
}

inline const char* version()
{
    return MINDSTACK_VERSION_STRING;
}

}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_VERSION_HPP__
