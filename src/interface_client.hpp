#ifndef INTERFACE_CLIENT_HPP
#define INTERFACE_CLIENT_HPP

#include <boost/asio.hpp>
#include <string>
#include <vector>

#include "content_rule.hpp"
#include "extension_filter.hpp"
#include "tcp_client.hpp"

class interface_client : private tcp_client
{
    public:
        enum result_t {
            ALLOWED,
            BLOCKED,
            COMMUNICATION_ERROR,
            LICENSE_ISSUE
        };

        interface_client(const boost::asio::ip::tcp::endpoint &endpoint);

        bool compare_custom(const content_rule::custom_bitset_t &list,
                const std::string &str);
        result_t check(const std::string &url,
                const content_rule &rule, std::string &base_res);

    private:
        std::vector<char> buffer_;
        extension_filter ext_;

        result_t do_check(const std::string &url,
                const content_rule &rule, std::string &base_res);
};

#endif
