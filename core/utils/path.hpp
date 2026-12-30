#ifndef _MINDSTACK_CORE_UTILS_PATH_HPP_
#define _MINDSTACK_CORE_UTILS_PATH_HPP_

#include <string>
#include <vector>
#include <cstddef>
#include <cerrno>
#include <unistd.h>

namespace mindstack
{
namespace utils
{

inline std::string parent_path(const std::string& path)
{
    if ( path.empty() ) {
        return std::string();
    }

    std::size_t slash = path.find_last_of('/');

    if ( slash == std::string::npos ) {
        return std::string();
    }

    return slash == 0 ? std::string("/") : path.substr(0, slash);
}

inline bool is_readable(const std::string& path)
{
    return ::access(path.c_str(), R_OK) == 0;
}

inline std::string current_work_dir()
{
    std::size_t size = 256;

    for ( ;; ) {
        std::vector<char> buffer(size, '\0');

        if ( ::getcwd(&buffer[0], buffer.size()) != 0 ) {
            return std::string(&buffer[0]);
        }

        if ( errno != ERANGE || size >= 65536 ) {
            return std::string();
        }

        size *= 2;
    }
}

inline std::string executable_dir()
{
    std::size_t size = 256;

    for ( ;; ) {
        std::vector<char> buffer(size, '\0');
        ssize_t length = ::readlink(
            "/proc/self/exe", &buffer[0], buffer.size() - 1);

        if ( length < 0 ) {
            return std::string();
        }

        if ( static_cast<std::size_t>(length) < buffer.size() - 1 ) {
            buffer[static_cast<std::size_t>(length)] = '\0';
            return parent_path(std::string(&buffer[0]));
        }

        if ( size >= 65536 ) {
            return std::string();
        }

        size *= 2;
    }
}

inline std::string find_project_root(const std::string& cwd,
    const std::string& exe_dir)
{
    std::string config_path = "/config/config.default.json";

    if ( !cwd.empty() && is_readable(cwd + config_path) ) {
        return cwd;
    }

    std::string dir = exe_dir;

    while ( !dir.empty() ) {
        if ( is_readable(dir + config_path) ) {
            return dir;
        }

        std::string parent = parent_path(dir);

        if ( parent == dir ) {
            break;
        }

        dir = parent;
    }

    return std::string();
}

inline std::string normalize_path(const std::string& path)
{
    if ( path.empty() ) {
        return "/";
    }

    std::string result = path;

    while ( result.size() > 1 && result[result.size() - 1] == '/' ) {
        result.erase(result.size() - 1);
    }

    return result;
}

inline bool is_safe_relative_path(const std::string& path)
{
    if ( path.empty() || path[0] == '/' ) {
        return false;
    }

    std::size_t begin = 0;

    while ( begin <= path.size() ) {
        std::size_t end = path.find('/', begin);

        if ( end == std::string::npos ) {
            end = path.size();
        }

        if ( path.substr(begin, end - begin) == ".." ) {
            return false;
        }

        begin = end + 1;
    }

    return true;
}

inline void split_path(const std::string& path,
    std::vector<std::string>& parts)
{
    parts.clear();

    std::size_t begin = 0;

    while ( begin < path.size() ) {
        if ( path[begin] == '/' ) {
            ++begin;
            continue;
        }

        std::size_t end = path.find('/', begin);

        if ( end == std::string::npos ) {
            end = path.size();
        }

        parts.push_back(path.substr(begin, end - begin));
        begin = end;
    }
}

}   // namespace utils
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_UTILS_PATH_HPP_
