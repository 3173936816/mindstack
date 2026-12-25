#ifndef _MINDSTACK_CORE_LOG_DETAIL_FILE_SINK_HPP_
#define _MINDSTACK_CORE_LOG_DETAIL_FILE_SINK_HPP_

#include <cstdio>
#include <memory>
#include <string>
#include <fstream>
#include <utility>
#include <stdexcept>

#include <ghc/filesystem.hpp>

#include "mindstack/core/log/detail/formatter.hpp"
#include "mindstack/core/log/detail/sink_base.hpp"

namespace mindstack
{
namespace log
{
namespace detail
{

class file_sink :
    public sink_base
{
public:
    typedef std::shared_ptr<file_sink> sptr_type;

public:
    file_sink(std::string file_name,
        std::size_t max_file_size, std::size_t max_file_count) :
        file_name_(std::move(file_name)),
        current_size_(0),
        max_file_size_(max_file_size),
        max_file_count_(max_file_count)
    {
        ghc::filesystem::path path(file_name_);
        if ( path.has_parent_path() ) {
            ghc::filesystem::create_directories(path.parent_path());
        }

        open_file();
    }

    ~file_sink()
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

    void log(record::sptr_type r) override
    {
        if ( !formatter_ ) {
            return;
        }

        std::string message = formatter_->format(r);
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
            ghc::filesystem::path dst = backup_name(i);
            ghc::filesystem::path src = backup_name(i - 1);

            if ( ghc::filesystem::exists(dst) ) {
                ghc::filesystem::remove(dst);
            }

            if ( ghc::filesystem::exists(src) ) {
                ghc::filesystem::rename(src, dst);
            }
        }

        ghc::filesystem::path first = backup_name(1);
        if ( ghc::filesystem::exists(first) ) {
            ghc::filesystem::remove(first);
        }

        if ( ghc::filesystem::exists(file_name_) ) {
            ghc::filesystem::rename(file_name_, first);
        }

        stream_.clear();
        open_file();
    }

    void open_file()
    {
        stream_.open(file_name_.c_str(),
            std::ios::out | std::ios::app | std::ios::binary);

        if ( !stream_.is_open() ) {
            throw std::runtime_error(
                "file_sink : cannot open file : " + file_name_);
        }

        stream_.seekp(0, std::ios::end);
        current_size_ = static_cast<std::size_t>(stream_.tellp());
    }

    std::string backup_name(std::size_t index) const
    {
        return file_name_ + "." + std::to_string(index);
    }

private:
    std::ofstream stream_;
    std::string file_name_;
    std::size_t current_size_;
    std::size_t max_file_size_;
    std::size_t max_file_count_;
};

}   // namespace detail
}   // namespace log
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_LOG_DETAIL_FILE_SINK_HPP_