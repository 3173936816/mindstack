#include <list>
#include <memory>
#include <string>
#include <stdexcept>

#include <nlohmann/json.hpp>

#include "mindstack/core/log/detail/console_sink.hpp"
#include "mindstack/core/log/detail/rotating_file_sink.hpp"

namespace mindstack
{
namespace core
{
namespace log
{
namespace detail
{

std::string dispatcher::require_string(const json_type& cfg,
    const std::string& key, const std::string& context) const
{
    if ( !cfg.contains(key) ) {
        throw std::runtime_error(context + " : missing '" + key + "'");
    }

    const json_type& value = cfg.at(key);

    if ( !value.is_string() ) {
        throw std::runtime_error(
            context + " : '" + key + "' must be a string");
    }

    return value.get<std::string>();
}

formatter::sptr_type dispatcher::resolve_formatter(const json_type& cfg,
    const formatter_registry_type& formatters, const std::string& context) const
{
    if ( !cfg.contains("formatter") ) {
        return formatter::sptr_type();
    }

    const json_type& value = cfg.at("formatter");

    if ( !value.is_string() ) {
        throw std::runtime_error(
            context + " : 'formatter' must be a string");
    }

    std::string name = value.get<std::string>();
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

    const json_type& value = log.at("flush_interval");

    if ( !value.is_number_integer() ) {
        throw std::runtime_error(
            "log.flush_interval must be an integer");
    }

    long long interval = value.get<long long>();

    if ( interval <= 0 ) {
        throw std::runtime_error(
            "log.flush_interval must be positive");
    }

    flush_interval_ = interval;
}

void dispatcher::parse_formatters(const json_type& log,
    formatter_registry_type& out) const
{
    out.clear();

    if ( !log.contains("formatters") ) {
        return;
    }

    const json_type& formatters = log.at("formatters");

    if ( !formatters.is_object() ) {
        throw std::runtime_error("log.formatters must be an object");
    }

    for ( auto iter = formatters.begin(); iter != formatters.end(); ++iter ) {
        const std::string& name = iter.key();
        const json_type& value = iter.value();
        std::string context = "log.formatters." + name;
        std::string pattern;

        if ( value.is_string() ) {
            pattern = value.get<std::string>();
        } else if ( value.is_object() ) {
            pattern = require_string(value, "pattern", context);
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

    const json_type& sinks = log.at("sinks");

    if ( !sinks.is_object() ) {
        throw std::runtime_error("log.sinks must be an object");
    }

    for ( auto iter = sinks.begin(); iter != sinks.end(); ++iter ) {
        const std::string& name = iter.key();
        const json_type& cfg = iter.value();
        std::string context = "log.sinks." + name;

        if ( !cfg.is_object() ) {
            throw std::runtime_error(context + " must be an object");
        }

        std::string type = require_string(cfg, "type", context);
        sink_base::sptr_type sink;

        if ( type == "console" ) {
            sink = std::make_shared<console_sink>();
        } else if ( type == "rotating_file" ) {
            std::string file = require_string(cfg, "file", context);
            std::size_t max_file_size =
                cfg.value("max_file_size", std::size_t(0));
            std::size_t max_file_count =
                cfg.value("max_file_count", std::size_t(3));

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

    if ( !log.contains("loggers") ) {
        throw std::runtime_error("log.loggers is required");
    }

    const json_type& loggers = log.at("loggers");

    if ( !loggers.is_object() ) {
        throw std::runtime_error("log.loggers must be an object");
    }

    for ( auto iter = loggers.begin(); iter != loggers.end(); ++iter ) {
        const std::string& name = iter.key();
        const json_type& cfg = iter.value();
        std::string context = "log.loggers." + name;

        if ( !cfg.is_object() ) {
            throw std::runtime_error(context + " must be an object");
        }

        level lv = level::info;

        if ( cfg.contains("level") ) {
            std::string level_name =
                require_string(cfg, "level", context);

            if ( !level_from_string(level_name, lv) ) {
                throw std::runtime_error(
                    context + " : unknown level '" + level_name + "'");
            }
        }

        logger::sptr_type lsptr = std::make_shared<logger>(name, lv);
        formatter::sptr_type logger_formatter =
            resolve_formatter(cfg, formatters, context);

        if ( cfg.contains("sinks") ) {
            const json_type& refs = cfg.at("sinks");

            if ( !refs.is_array() ) {
                throw std::runtime_error(
                    context + ".sinks must be an array");
            }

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
}   // namespace core
}   // namespace mindstack
