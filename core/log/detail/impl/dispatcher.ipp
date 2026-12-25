#include <list>
#include <memory>
#include <string>
#include <limits>
#include <stdexcept>

#include <nlohmann/json.hpp>

#include "mindstack/core/util/json.hpp"
#include "mindstack/core/log/detail/console_sink.hpp"
#include "mindstack/core/log/detail/rotating_file_sink.hpp"

namespace mindstack
{
namespace log
{
namespace detail
{

formatter::sptr_type dispatcher::resolve_formatter(const json_type& cfg,
    const formatter_registry_type& formatters, const std::string& context) const
{
    if ( !cfg.contains("formatter") ) {
        return formatter::sptr_type();
    }

    std::string name = util::require_string(cfg, "formatter", context);
    auto iter = formatters.find(name);

    if ( iter != formatters.end() ) {
        return iter->second;
    }

    if ( name.find('%') != std::string::npos ) {
        return std::make_shared<formatter>(name);
    }

    if ( name == "default" ) {
        return std::make_shared<formatter>();
    }

    throw std::runtime_error(
        context + " : unknown formatter '" + name + "'");
}

void dispatcher::parse_flush_interval(const json_type& log)
{
    if ( !log.contains("flush_interval") ) {
        return;
    }

    flush_interval_ = util::require_integer_in_range(log, "flush_interval",
        1, std::numeric_limits<long long>::max(), "log");
}

void dispatcher::parse_formatters(const json_type& log,
    formatter_registry_type& out) const
{
    out.clear();

    if ( !log.contains("formatters") ) {
        return;
    }

    const json_type& formatters = util::require_object(log, "formatters", "log");

    for ( auto iter = formatters.begin(); iter != formatters.end(); ++iter ) {
        const std::string& name = iter.key();
        const json_type& value = iter.value();
        std::string context = "log.formatters." + name;
        std::string pattern;

        if ( value.is_string() ) {
            pattern = value.get<std::string>();
        } else if ( value.is_object() ) {
            pattern = util::require_string(value, "pattern", context);
        } else {
            throw std::runtime_error(
                context + " must be a string or an object");
        }

        out[name] = std::make_shared<formatter>(pattern);
    }
}

void dispatcher::parse_sinks(const json_type& log,
    const formatter_registry_type& formatters, sink_registry_type& out) const
{
    out.clear();

    if ( !log.contains("sinks") ) {
        return;
    }

    const json_type& sinks = util::require_object(log, "sinks", "log");

    for ( auto iter = sinks.begin(); iter != sinks.end(); ++iter ) {
        const std::string& name = iter.key();
        const json_type& cfg = util::require_object(sinks, name, "log.sinks");
        std::string context = "log.sinks." + name;

        std::string type = util::require_string(cfg, "type", context);
        sink_base::sptr_type sink;

        if ( type == "console" ) {
            sink = std::make_shared<console_sink>();
        } else if ( type == "rotating_file" ) {
            std::string file = util::require_string(cfg, "file", context);
            std::size_t max_file_size = static_cast<std::size_t>(
                util::get_integer_in_range(cfg, "max_file_size", 0, 0,
                    std::numeric_limits<long long>::max(), context));
            std::size_t max_file_count = static_cast<std::size_t>(
                util::get_integer_in_range(cfg, "max_file_count", 3, 0,
                    std::numeric_limits<long long>::max(), context));

            try {
                sink = std::make_shared<rotating_file_sink>(
                    file, max_file_size, max_file_count);
            } catch ( const std::exception& e ) {
                throw std::runtime_error(context + " : " + e.what());
            }
        } else {
            throw std::runtime_error(
                context + " : unknown sink type '" + type + "'");
        }

        formatter::sptr_type fmt =
            resolve_formatter(cfg, formatters, context);

        if ( fmt ) {
            sink->set_formatter(fmt);
        }

        out[name] = sink;
    }
}

void dispatcher::parse_loggers(const json_type& log,
    const formatter_registry_type& formatters,
    const sink_registry_type& sinks, std::list<logger::sptr_type>& out) const
{
    out.clear();

    const json_type& loggers = util::require_object(log, "loggers", "log");

    for ( auto iter = loggers.begin(); iter != loggers.end(); ++iter ) {
        const std::string& name = iter.key();
        const json_type& cfg =
            util::require_object(loggers, name, "log.loggers");
        std::string context = "log.loggers." + name;

        level lv = level::info;

        if ( cfg.contains("level") ) {
            std::string level_name =
                util::require_string(cfg, "level", context);

            if ( !level_from_string(level_name, lv) ) {
                throw std::runtime_error(
                    context + " : unknown level '" + level_name + "'");
            }
        }

        logger::sptr_type lsptr = std::make_shared<logger>(name, lv);
        formatter::sptr_type logger_formatter =
            resolve_formatter(cfg, formatters, context);

        if ( cfg.contains("sinks") ) {
            const json_type& refs = util::require_array(cfg, "sinks", context);

            for ( auto ref = refs.begin(); ref != refs.end(); ++ref ) {
                if ( !ref->is_string() ) {
                    throw std::runtime_error(
                        context + ".sinks entries must be strings");
                }

                std::string sink_name = ref->get<std::string>();
                auto found = sinks.find(sink_name);

                if ( found == sinks.end() ) {
                    throw std::runtime_error(
                        context + " : unknown sink '" + sink_name + "'");
                }

                const sink_base::sptr_type& sink = found->second;

                if ( !sink->get_formatter() && logger_formatter ) {
                    sink->set_formatter(logger_formatter);
                }

                lsptr->add_sink(sink);
            }
        }

        out.push_back(lsptr);
    }
}

}   // namespace detail
}   // namespace log
}   // namespace mindstack
