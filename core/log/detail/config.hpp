#ifndef _MINDSTACK_CORE_LOG_DETAIL_CONFIG_HPP_
#define _MINDSTACK_CORE_LOG_DETAIL_CONFIG_HPP_

#include <string>
#include <vector>
#include <cstddef>

#include "mindstack/core/json.hpp"

namespace mindstack
{
namespace log
{
namespace detail
{

struct sink
{
    std::string name_;
    std::string type_;
    std::string pattern_;

    std::string file_;
    std::size_t max_file_size_;
    std::size_t max_file_count_;
};

struct logger
{
    std::string name_;
    std::string level_;
    std::vector<std::string> sink_refs_;
};

struct config
{
    bool enable_;
    std::size_t queue_size_;
    std::size_t thread_count_;
    std::size_t flush_interval_sec_;

    std::vector<sink> sinks_;
    std::vector<logger> loggers_;
};

inline bool load_config_from_json(const json_type& jconfig,
    config& out_config, std::string& reason)
{
    if ( !jconfig.is_object() ) {
        reason = "Config must be an object";
        return false;
    }

    if ( !jconfig.contains("log") ) {
        reason = "Missing config key: 'mindstack.log'";
        return false;
    }

    if ( !jconfig.at("log").is_object() ) {
        reason = "Config key 'mindstack.log' must be an object";
        return false;
    }

    const json_type& log_config = jconfig.at("log");

    if ( log_config.contains("enable") ) {
        if ( !log_config.at("enable").is_boolean() ) {
            reason = "Config key 'mindstack.log.enable' must be a boolean";
            return false;
        }
        out_config.enable_ = log_config.at("enable").get<bool>();
    } else {
        // defalut enable
        out_config.enable_ = true;
    }

    if ( log_config.contains("queue_size") ) {
        const json_type& jqueue_size = log_config.at("queue_size");
        if ( !jqueue_size.is_number_unsigned() && !jqueue_size.is_number_integer() ) {
            reason = "Config key 'mindstack.log.queue_size' must be a non-negative integer";
            return false;
        }
        out_config.queue_size_ = jqueue_size.get<std::size_t>();
    } else {
        // default queue size 8192
        out_config.queue_size_ = 8192;
    }

    if ( log_config.contains("thread_count") ) {
        const json_type& jthread_count = log_config.at("thread_count");
        if ( !jthread_count.is_number_unsigned() && !jthread_count.is_number_integer() ) {
            reason = "Config key 'mindstack.log.thread_count' must be a non-negative integer";
            return false;
        }
        out_config.thread_count_ = jthread_count.get<std::size_t>();
    } else {
        // default thread count 1
        out_config.thread_count_ = 1;
    }

    if ( log_config.contains("flush_interval_sec") ) {
        const json_type& jflush_interval = log_config.at("flush_interval_sec");
        if ( !jflush_interval.is_number_unsigned() && !jflush_interval.is_number_integer() ) {
            reason = "Config key 'mindstack.log.flush_interval_sec' must be a non-negative integer";
            return false;
        }
        out_config.flush_interval_sec_ = jflush_interval.get<std::size_t>();
    } else {
        // default flush interval 3 seconds
        out_config.flush_interval_sec_ = 3;
    }

    if ( !log_config.contains("sinks") ) {
        reason = "Missing config key: 'mindstack.log.sinks'";
        return false;
    }

    if ( !log_config.at("sinks").is_array() ) {
        reason = "Config key 'mindstack.log.sinks' must be an array";
        return false;
    }

    const json_type& jsinks = log_config.at("sinks");

    for ( std::size_t i = 0; i < jsinks.size(); ++i ) {
        const std::string path = "mindstack.log.sinks[" + std::to_string(i) + "]";
        const json_type& jsink = jsinks.at(i);

        if ( !jsink.is_object() ) {
            reason = "Config key '" + path + "' must be an object";
            return false;
        }

        sink sink_config;

        if ( !jsink.contains("name") ) {
            reason = "Missing config key: '" + path + ".name'";
            return false;
        }
        if ( !jsink.at("name").is_string() ) {
            reason = "Config key '" + path + ".name' must be a string";
            return false;
        }
        sink_config.name_ = jsink.at("name").get<std::string>();

        if ( !jsink.contains("type") ) {
            reason = "Missing config key: '" + path + ".type'";
            return false;
        }
        if ( !jsink.at("type").is_string() ) {
            reason = "Config key '" + path + ".type' must be a string";
            return false;
        }
        sink_config.type_ = jsink.at("type").get<std::string>();

        if ( jsink.contains("pattern") ) {
            if ( !jsink.at("pattern").is_string() ) {
                reason = "Config key '" + path + ".pattern' must be a string";
                return false;
            }
            sink_config.pattern_ = jsink.at("pattern").get<std::string>();
        }

        if ( sink_config.type_ == "rotating_file" ) {
            if ( !jsink.contains("file") ) {
                reason = "Missing config key: '" + path + ".file'";
                return false;
            }
            if ( !jsink.at("file").is_string() ) {
                reason = "Config key '" + path + ".file' must be a string";
                return false;
            }
            sink_config.file_ = jsink.at("file").get<std::string>();

            if ( jsink.contains("max_file_size") ) {
                const json_type& jsize = jsink.at("max_file_size");
                if ( !jsize.is_number_unsigned() && !jsize.is_number_integer() ) {
                    reason = "Config key '" + path + ".max_file_size' must be a non-negative integer";
                    return false;
                }
                sink_config.max_file_size_ = jsize.get<std::size_t>();
            } else {
                sink_config.max_file_size_ = 1048576 * 10;
            }

            if ( jsink.contains("max_file_count") ) {
                const json_type& jcount = jsink.at("max_file_count");
                if ( !jcount.is_number_unsigned() && !jcount.is_number_integer() ) {
                    reason = "Config key '" + path + ".max_file_count' must be a non-negative integer";
                    return false;
                }
                sink_config.max_file_count_ = jcount.get<std::size_t>();
            } else {
                sink_config.max_file_count_ = 3;
            }
        }

        out_config.sinks_.push_back(std::move(sink_config));
    }

    if ( !log_config.contains("loggers") ) {
        reason = "Missing config key: 'mindstack.log.loggers'";
        return false;
    }

    if ( !log_config.at("loggers").is_array() ) {
        reason = "Config key 'mindstack.log.loggers' must be an array";
        return false;
    }

    const json_type& jloggers = log_config.at("loggers");

    for ( std::size_t i = 0; i < jloggers.size(); ++i ) {
        const std::string path = "mindstack.log.loggers[" + std::to_string(i) + "]";
        const json_type& jlogger = jloggers.at(i);

        if ( !jlogger.is_object() ) {
            reason = "Config key '" + path + "' must be an object";
            return false;
        }

        logger logger_config;

        if ( !jlogger.contains("name") ) {
            reason = "Missing config key: '" + path + ".name'";
            return false;
        }
        if ( !jlogger.at("name").is_string() ) {
            reason = "Config key '" + path + ".name' must be a string";
            return false;
        }
        logger_config.name_ = jlogger.at("name").get<std::string>();

        if ( jlogger.contains("level") ) {
            if ( !jlogger.at("level").is_string() ) {
                reason = "Config key '" + path + ".level' must be a string";
                return false;
            }
            logger_config.level_ = jlogger.at("level").get<std::string>();
        } else {
            logger_config.level_ = "info";
        }

        if ( !jlogger.contains("sink_refs") ) {
            reason = "Missing config key: '" + path + ".sink_refs'";
            return false;
        }
        if ( !jlogger.at("sink_refs").is_array() ) {
            reason = "Config key '" + path + ".sink_refs' must be an array";
            return false;
        }

        for ( const auto& jref : jlogger.at("sink_refs") ) {
            if ( !jref.is_string() ) {
                reason = "Config key '" + path + ".sink_refs' entries must be strings";
                return false;
            }
            logger_config.sink_refs_.push_back(jref.get<std::string>());
        }

        out_config.loggers_.push_back(std::move(logger_config));
    }

    return true;
}

}   // namespace detail
}   // namespace log
}   // namsespace mindstack

#endif  // _MINDSTACK_CORE_LOG_DETAIL_CONFIG_HPP_