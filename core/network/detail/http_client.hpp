#ifndef _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_CLIENT_HPP_
#define _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_CLIENT_HPP_

#include <memory>
#include <string>
#include <utility>

#include "mindstack/core/types.hpp"
#include "mindstack/core/noncopyable.hpp"

namespace mindstack
{
namespace core
{
namespace network
{
namespace detail
{

class http_client :
    private noncopyable
{
public:
    typedef std::shared_ptr<http_client> sptr_type;

public:
    explicit http_client(std::string base_url);

    const std::string& get_base_url() const
    {
        return base_url_;
    }

    bool call(const request_type& request,
        response_type& response, long long timeout_ms) const;

private:
    std::string base_url_;
};

inline http_client::sptr_type create_http_client(std::string base_url)
{
    return std::make_shared<http_client>(std::move(base_url));
}

}   // namespace detail
}   // namespace network
}   // namespace core
}   // namespace mindstack

#include "mindstack/core/network/detail/impl/http_client.ipp"

#endif  // _MINDSTACK_CORE_NETWORK_DETAIL_HTTP_CLIENT_HPP_
