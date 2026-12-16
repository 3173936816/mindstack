#ifndef __MINDSTACK_CORE_LOG_DETAIL_ROTATING_FILE_SINK_HPP__
#define __MINDSTACK_CORE_LOG_DETAIL_ROTATING_FILE_SINK_HPP__

#include <cstdio>
#include <memory>
#include <string>
#include <fstream>
#include <utility>
#include <stdexcept>

#include "mindstack/core/log/detail/formatter.hpp"
#include "mindstack/core/log/detail/sink_base.hpp"

namespace mindstack
{
namespace core
{
namespace log
{
namespace detail
{

class rotating_file_sink :
    public sink_base
{
public:
    typedef std::shared_ptr<rotating_file_sink> sptr_type;

public:
    rotating_file_sink(std::string file_name,
        std::size_t max_file_size, std::size_t max_file_count) :
        file_name_(std::move(file_name)),
        max_file_size_(max_file_size),
        max_file_count_(max_file_count),
        current_size_(0)
    {
        open_file();
    }

    ~rotating_file_sink()
    {
        if ( stream_.is_open() ) {
            stream_.flush();
        }
    }

    void flush() override
    {
        if ( stream_.is_open() ) {
            stream_.flush();
        }
    }

    void log(event::sptr_type esptr) override
    {
        if ( !formatter_ ) {
            return;
        }

        std::string message = formatter_->format(esptr);
        if ( should_rotate(message.size()) ) {
            rotate();
        }

        stream_ << message;
        current_size_ += message.size();
    }

private:
    bool should_rotate(std::size_t message_size) const
    {
        return max_file_size_ > 0 &&
            max_file_count_ > 0 &&
            current_size_ > 0 &&
            current_size_ + message_size > max_file_size_;
    }

    void rotate()
    {
        if ( stream_.is_open() ) {
            stream_.flush();
            stream_.close();
        }

        for ( std::size_t i = max_file_count_; i > 1; --i ) {
            std::string dst = backup_name(i);
            std::string src = backup_name(i - 1);
            ::remove(dst.c_str());
            ::rename(src.c_str(), dst.c_str());
        }

        std::string first = backup_name(1);
        ::remove(first.c_str());
        ::rename(file_name_.c_str(), first.c_str());

        stream_.clear();
        open_file();
    }

    void open_file()
    {
        stream_.open(file_name_.c_str(),
            std::ios::out | std::ios::app | std::ios::binary);

        if ( !stream_.is_open() ) {
            throw std::runtime_error(
                "rotating_file_sink : cannot open file : " + file_name_);
        }

        stream_.seekp(0, std::ios::end);
        current_size_ = static_cast<std::size_t>(stream_.tellp());
    }

    std::string backup_name(std::size_t index) const
    {
        return file_name_ + "." + std::to_string(index);
    }

private:
    std::string file_name_;
    std::size_t max_file_size_;
    std::size_t max_file_count_;
    std::ofstream stream_;
    std::size_t current_size_;
};

}   // namespace detail
}   // namespace log
}   // namespace core
}   // namespace mindstack

#endif  // __MINDSTACK_CORE_LOG_DETAIL_ROTATING_FILE_SINK_HPP__
