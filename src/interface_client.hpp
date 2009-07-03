#ifndef INTERFACE_CLIENT_HPP
#define INTERFACE_CLIENT_HPP

#include <boost/asio.hpp>
#include <string>
#include <vector>

#include "content_rule.hpp"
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

        result_t check(const std::string &url,
                const content_rule &rule, std::string &base_res);

    private:
        std::vector<char> buffer_;
};

#endif
