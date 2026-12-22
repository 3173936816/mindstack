#ifndef _MINDSTACK_CORE_DB_MYSQL_DETAIL_RESULT_HPP_
#define _MINDSTACK_CORE_DB_MYSQL_DETAIL_RESULT_HPP_

#include <list>
#include <string>
#include <vector>
#include <utility>
#include <cstddef>

#include "mindstack/core/db/mysql/detail/error.hpp"
#include "mindstack/core/db/mysql/detail/value.hpp"

namespace mindstack
{
namespace core
{
namespace db
{
namespace mysql
{
namespace detail
{

class result
{
public:
    typedef std::list<std::string> columns_type;
    typedef std::vector<value> row_type;
    typedef std::list<row_type> rows_type;

public:
    result() : rows_(), columns_() {}

    void clear()
    {
        rows_.clear();
        columns_.clear();
    }

    bool empty() const
    {
        return rows_.empty();
    }

    std::size_t get_column_count() const
    {
        return columns_.size();
    }

    std::size_t get_row_count() const
    {
        return rows_.size();
    }

    const columns_type& get_columns() const
    {
        return columns_;
    }

    const rows_type& get_rows() const
    {
        return rows_;
    }

    bool has_column(const std::string& name) const
    {
        return find_column_index(name) != columns_.size();
    }

    std::size_t find_column_index(const std::string& name) const
    {
        std::size_t index = 0;

        for ( auto iter = columns_.begin();
                iter != columns_.end(); ++iter, ++index ) {
            if ( *iter == name ) {
                return index;
            }
        }

        return columns_.size();
    }

    const value& get_value(const row_type& row,
        const std::string& column) const
    {
        std::size_t index = find_column_index(column);

        if ( index == columns_.size() ) {
            throw db_error(
                "db::result::get_value : unknown column '" + column + "'");
        }

        return get_value(row, index);
    }

    const value& get_value(const row_type& row, std::size_t index) const
    {
        if ( index >= row.size() ) {
            throw db_error(
                "db::result::get_value : column index out of range");
        }

        return row[index];
    }

    void add_column(std::string name)
    {
        columns_.push_back(std::move(name));
    }

    void add_row(row_type row)
    {
        rows_.push_back(std::move(row));
    }

private:
    rows_type rows_;
    columns_type columns_;
};

}   // namespace detail
}   // namespace mysql
}   // namespace db
}   // namespace core
}   // namespace mindstack

#endif  // _MINDSTACK_CORE_DB_MYSQL_DETAIL_RESULT_HPP_
