#include <ctime>
#include <memory>
#include <string>
#include <sstream>
#include <utility>

namespace mindstack
{
namespace log
{
namespace detail
{

namespace item
{

class literal_item :
    public formatter::item_base
{
public:
    explicit literal_item(std::string text) :
        text_(std::move(text)) {}

    void format(record::sptr_type,
        std::ostringstream& oss) const override
    {
        oss << text_;
    }

private:
    std::string text_;
};

class level_item :
    public formatter::item_base
{
public:
    void format(record::sptr_type r,
        std::ostringstream& oss) const override
    {
        oss << level_to_string(r->level_);
    }
};

class pid_item :
    public formatter::item_base
{
public:
    void format(record::sptr_type r,
        std::ostringstream& oss) const override
    {
        oss << r->pid_;
    }
};

class thread_id_item :
    public formatter::item_base
{
public:
    void format(record::sptr_type r,
        std::ostringstream& oss) const override
    {
        oss << r->tid_;
    }
};

class timestamp_item :
    public formatter::item_base
{
public:
    explicit timestamp_item(std::string date_pattern) :
        date_pattern_(date_pattern.empty()
        ? std::string("%Y-%m-%d %H:%M:%S")
        : std::move(date_pattern)) {}

    void format(record::sptr_type r,
        std::ostringstream& oss) const override
    {
        std::time_t timestamp = r->timestamp_;

        struct tm tm_value;
        ::localtime_r(&timestamp, &tm_value);

        char buffer[256];
        std::size_t size = ::strftime(buffer,
            sizeof(buffer), date_pattern_.c_str(), &tm_value);
        oss << std::string(buffer, size);
    }

private:
    std::string date_pattern_;
};

class file_name_item :
    public formatter::item_base
{
public:
    void format(record::sptr_type r,
        std::ostringstream& oss) const override
    {
        oss << r->file_name_;
    }
};

class file_line_item :
    public formatter::item_base
{
public:
    void format(record::sptr_type r,
        std::ostringstream& oss) const override
    {
        oss << r->file_line_;
    }
};

class logger_name_item :
    public formatter::item_base
{
public:
    void format(record::sptr_type r,
        std::ostringstream& oss) const override
    {
        oss << r->logger_name_;
    }
};

class message_item :
    public formatter::item_base
{
public:
    void format(record::sptr_type r,
        std::ostringstream& oss) const override
    {
        oss << r->oss_context_.str();
    }
};

class tab_item :
    public formatter::item_base
{
public:
    void format(record::sptr_type,
        std::ostringstream& oss) const override
    {
        oss << '\t';
    }
};

class enter_item :
    public formatter::item_base
{
public:
    void format(record::sptr_type,
        std::ostringstream& oss) const override
    {
        oss << '\n';
    }
};

}   // namespace item

void formatter::parse_pattern()
{
    std::string literal;
    items_.clear();

    auto flush_literal = [this, &literal]() {
        if ( !literal.empty() ) {
            items_.push_back(std::make_shared<item::literal_item>(literal));
            literal.clear();
        }
    };

    for ( std::size_t i = 0; i < pattern_.size(); ++i ) {
        char ch = pattern_[i];

        if ( ch != '%' ) {
            literal.push_back(ch);
            continue;
        }

        if ( i + 1 >= pattern_.size() ) {
            literal.push_back('%');
            break;
        }

        char spec = pattern_[++i];

        switch ( spec ) {
            case '%' : {
                literal.push_back('%');
                break;
            }

            case 'l' : {
                flush_literal();
                items_.push_back(std::make_shared<item::level_item>());
                break;
            }
    
            case 'p' : {
                flush_literal();
                items_.push_back(std::make_shared<item::pid_item>());
                break;
            }

            case 't' : {
                flush_literal();
                items_.push_back(std::make_shared<item::thread_id_item>());
                break;
            }

            case 'd' : {
                std::string date_pattern;
                if ( i + 1 < pattern_.size() && pattern_[i + 1] == '{' ) {
                    std::size_t begin = i + 2;
                    std::size_t end = pattern_.find('}', begin);

                    if ( end != std::string::npos ) {
                        date_pattern = pattern_.substr(begin, end - begin);
                        i = end;
                    }
                }

                flush_literal();
                items_.push_back(std::make_shared<item::timestamp_item>(date_pattern));
                break;
            }

            case 'f' : {
                flush_literal();
                items_.push_back(std::make_shared<item::file_name_item>());
                break;
            }

            case 'n' : {
                flush_literal();
                items_.push_back(std::make_shared<item::file_line_item>());
                break;
            }

            case 'c' : {
                flush_literal();
                items_.push_back(std::make_shared<item::logger_name_item>());
                break;
            }

            case 'm' : {
                flush_literal();
                items_.push_back(std::make_shared<item::message_item>());
                break;
            }

            case 'T' : {
                flush_literal();
                items_.push_back(std::make_shared<item::tab_item>());
                break;
            }

            case 'E' : {
                flush_literal();
                items_.push_back(std::make_shared<item::enter_item>());
                break;
            }

            default : {
                literal.push_back('%');
                literal.push_back(spec);
                break;
            }
        }
    }

    flush_literal();
}

}   // namespace detail
}   // namespace log
}   // namespace mindstack