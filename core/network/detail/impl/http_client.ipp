#include <cctype>
#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>
#include <stdexcept>

#include <curl/curl.h>

#include "mindstack/core/log/log.hpp"

namespace mindstack
{
namespace core
{
namespace network
{
namespace detail
{

struct http_client_call_context
{
    response_type* response;
};

inline void http_client_init()
{
    static bool initialized = []() {
        curl_global_init(CURL_GLOBAL_DEFAULT);
        return true;
    }();
    (void)initialized;
}

inline std::string http_client_trim(const std::string& value)
{
    std::size_t begin = 0;

    while ( begin < value.size()
            && ( value[begin] == ' ' || value[begin] == '\t' ) ) {
        ++begin;
    }

    std::size_t end = value.size();

    while ( end > begin
            && ( value[end - 1] == ' ' || value[end - 1] == '\t'
                || value[end - 1] == '\r' || value[end - 1] == '\n' ) ) {
        --end;
    }

    return value.substr(begin, end - begin);
}

inline bool http_client_equals_ignore_case(const std::string& left,
    const std::string& right)
{
    if ( left.size() != right.size() ) {
        return false;
    }

    for ( std::size_t i = 0; i < left.size(); ++i ) {
        if ( std::tolower(static_cast<unsigned char>(left[i]))
                != std::tolower(static_cast<unsigned char>(right[i])) ) {
            return false;
        }
    }

    return true;
}

inline std::size_t http_client_on_header(char* data,
    std::size_t size, std::size_t count, void* userdata)
{
    std::size_t length = size * count;
    http_client_call_context* context =
        static_cast<http_client_call_context*>(userdata);
    response_type& response = *context->response;

    std::string line(data, length);

    while ( !line.empty()
            && ( line[line.size() - 1] == '\r'
                || line[line.size() - 1] == '\n' ) ) {
        line.erase(line.size() - 1);
    }

    if ( line.empty() ) {
        return length;
    }

    if ( line.compare(0, 5, "HTTP/") == 0 ) {
        std::size_t first_space = line.find(' ');

        if ( first_space == std::string::npos ) {
            return length;
        }

        version_type version = version_type::http_1_1;
        std::string version_text = line.substr(0, first_space);

        if ( version_from_string(version_text, version) ) {
            response.set_version(version);
        }

        std::size_t second_space = line.find(' ', first_space + 1);
        std::string status_text = line.substr(first_space + 1,
            second_space == std::string::npos
                ? std::string::npos : second_space - first_space - 1);
        std::string reason = second_space == std::string::npos
            ? std::string() : line.substr(second_space + 1);

        status_type status = status_type::ok;

        if ( !status_from_string(status_text, status) ) {
            status = static_cast<status_type>(
                std::atoi(status_text.c_str()));
        }

        response.remove_all_fields();
        response.set_status(status);
        response.set_reason(reason);

        return length;
    }

    std::size_t colon = line.find(':');

    if ( colon != std::string::npos ) {
        response.set_field(line.substr(0, colon),
            http_client_trim(line.substr(colon + 1)));
    }

    return length;
}

inline std::size_t http_client_on_body(char* data,
    std::size_t size, std::size_t count, void* userdata)
{
    std::size_t length = size * count;
    http_client_call_context* context =
        static_cast<http_client_call_context*>(userdata);
    lcy::bytra::flat_buffer& buffer =
        context->response->body_container();

    if ( length > 0 ) {
        auto view = buffer.prepare(length);
        std::memcpy(view.data(), data, length);
        buffer.commit(length);
    }

    return length;
}

inline http_client::http_client(std::string base_url) :
    base_url_(std::move(base_url))
{
    while ( base_url_.size() > 1
            && base_url_[base_url_.size() - 1] == '/' ) {
        base_url_.erase(base_url_.size() - 1);
    }

    if ( base_url_.empty() ) {
        throw std::runtime_error(
            "http_client::http_client : base url is empty");
    }

    if ( base_url_.compare(0, 7, "http://") != 0
            && base_url_.compare(0, 8, "https://") != 0 ) {
        throw std::runtime_error(
            "http_client::http_client : invalid base url '"
            + base_url_ + "'");
    }

    http_client_init();
}

inline bool http_client::call(request_type& request,
    response_type& response, long long timeout_ms) const
{
    response = response_type();

    CURL* curl = curl_easy_init();

    if ( curl == 0 ) {
        MINDSTACK_LOG_WARN("root")
            << "http_client : curl_easy_init failed";
        return false;
    }

    std::string target = request.get_target();
    std::string url = target;

    if ( url.compare(0, 7, "http://") != 0
            && url.compare(0, 8, "https://") != 0 ) {
        if ( url.empty() || url[0] != '/' ) {
            url.insert(0, "/");
        }

        url = base_url_ + url;
    }

    std::string method = method_to_string(request.get_method(), "GET");
    long timeout = timeout_ms > 0
        ? static_cast<long>(timeout_ms) : 0L;

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_NOSIGNAL, 1L);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 0L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, timeout);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, timeout);
    curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());

    struct curl_slist* headers =
        curl_slist_append(0, "Expect:");

    for ( auto iter = request.field_begin();
            iter != request.field_end(); ++iter ) {
        if ( http_client_equals_ignore_case(iter->first, "Content-Length")
                || http_client_equals_ignore_case(iter->first,
                    "Transfer-Encoding") ) {
            continue;
        }

        headers = curl_slist_append(headers,
            (iter->first + ": " + iter->second).c_str());
    }

    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);

    lcy::bytra::flat_buffer& request_body = request.body_container();
    std::size_t request_body_size = request_body.size();
    bool send_body = request_body_size > 0
        || method == "POST" || method == "PUT" || method == "PATCH";

    if ( send_body ) {
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS,
            request_body_size > 0 ? request_body.data() : "");
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE_LARGE,
            static_cast<curl_off_t>(request_body_size));
    }

    http_client_call_context context;
    context.response = &response;

    char error_buffer[CURL_ERROR_SIZE];
    error_buffer[0] = '\0';

    curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION,
        &http_client_on_header);
    curl_easy_setopt(curl, CURLOPT_HEADERDATA, &context);
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION,
        &http_client_on_body);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &context);
    curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, error_buffer);

    CURLcode result = curl_easy_perform(curl);

    if ( headers != 0 ) {
        curl_slist_free_all(headers);
    }

    curl_easy_cleanup(curl);

    if ( result != CURLE_OK ) {
        std::string message = error_buffer[0] != '\0'
            ? error_buffer : curl_easy_strerror(result);

        MINDSTACK_LOG_WARN("root")
            << "http_client : call " << method << " " << url
            << " failed : " << message;

        response = response_type();
        return false;
    }

    return true;
}

}   // namespace detail
}   // namespace network
}   // namespace core
}   // namespace mindstack
