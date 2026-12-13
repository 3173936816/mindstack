#ifndef __MINDSTACK_APP_SERVICE_DASHBOARD_SERVICE_HPP__
#define __MINDSTACK_APP_SERVICE_DASHBOARD_SERVICE_HPP__

#include <atomic>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>

#include "mindstack/core/version.hpp"
#include "mindstack/core/web/web.hpp"
#include "mindstack/app/helper/time.hpp"

namespace mindstack
{
namespace app
{

MINDSTACK_WEB_DEFINE_SERVICE(dashboard_service)
{
public:
    typedef ::mindstack::core::json_type json_type;

public:
    dashboard_service() : start_(std::time(0)), requests_(0) {}

    MINDSTACK_WEB_DEFINE_SERVICE_FUNCTION(record_request)
    {
        requests_.fetch_add(1);
    }

    MINDSTACK_WEB_DEFINE_SERVICE_FUNCTION(dashboard)
    {
        ctx.render("dashboard.html", snapshot());
    }

    MINDSTACK_WEB_DEFINE_SERVICE_FUNCTION(status)
    {
        ctx.set_json_body(snapshot());
    }

    MINDSTACK_WEB_DEFINE_SERVICE_FUNCTION(greet, const std::string& name)
    {
        ctx.set_content_type("text/plain; charset=utf-8");
        ctx.set_body("Hello, " + name + "!");
    }

private:
    json_type snapshot()
    {
        auto helper = MINDSTACK_WEB_GET_HELPER(time_helper);

        json_type data = json_type::object();
        data["name"] = "mindstack";
        data["version"] = ::mindstack::core::version();
        data["uptime"] = get_uptime();
        data["requests"] = requests_.load();
        data["memory"] = get_memory();
        data["threads"] = get_threads();
        data["time"] = helper->now();
        data["features"] = get_features();

        return data;
    }

    std::string get_uptime() const
    {
        long long seconds =
            static_cast<long long>(std::time(0) - start_);

        if ( seconds < 0 ) {
            seconds = 0;
        }

        long long hours = seconds / 3600;
        long long minutes = (seconds % 3600) / 60;
        long long remain = seconds % 60;

        std::ostringstream stream;

        if ( hours > 0 ) {
            stream << hours << "h " << minutes << "m " << remain << "s";
        } else if ( minutes > 0 ) {
            stream << minutes << "m " << remain << "s";
        } else {
            stream << remain << "s";
        }

        return stream.str();
    }

    std::string get_memory()
    {
        std::string value = read_proc_status("VmRSS:");

        if ( value.empty() ) {
            return "n/a";
        }

        std::ostringstream stream;

        // VmRSS is reported in kB.
        stream << std::fixed << std::setprecision(1)
            << ( std::atof(value.c_str()) / 1024.0 ) << " MB";

        return stream.str();
    }

    std::string get_threads()
    {
        std::string value = read_proc_status("Threads:");

        return value.empty() ? "n/a" : value;
    }

    json_type get_features()
    {
        static const char* names[] = {
            "controller",
            "middleware",
            "service",
            "helper",
            "view",
            "schedule"
        };

        json_type features = json_type::array();

        for ( const char* name : names ) {
            features.push_back(json_type{{"name", name}});
        }

        return features;
    }

    std::string read_proc_status(const std::string& key)
    {
        std::ifstream stream("/proc/self/status");

        if ( !stream ) {
            return std::string();
        }

        std::string line;

        while ( std::getline(stream, line) ) {
            if ( line.compare(0, key.size(), key) != 0 ) {
                continue;
            }

            std::string value = line.substr(key.size());
            std::size_t begin = value.find_first_not_of(" \t");

            if ( begin == std::string::npos ) {
                return std::string();
            }

            value.erase(0, begin);

            std::size_t end = value.find_first_of(" \t");

            if ( end != std::string::npos ) {
                value.erase(end);
            }

            return value;
        }

        return std::string();
    }

private:
    std::time_t start_;
    std::atomic<std::size_t> requests_;
};

}   // namespace app
}   // namespace mindstack

#endif  // __MINDSTACK_APP_SERVICE_DASHBOARD_SERVICE_HPP__
