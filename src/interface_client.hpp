#ifndef INTERFACE_CLIENT_HPP
#define INTERFACE_CLIENT_HPP

#include <boost/asio.hpp>
#include <string>

#include "config.hpp"
#include "config_manager.hpp"
#include "content_rule.hpp"
#include "extension_filter.hpp"
#include "query_result.hpp"
#include "stream_client.hpp"

class interface_client
    : private stream_client<
#ifdef INTERFACE_USING_LOCAL_SOCKET
          boost::asio::local::stream_protocol,
#else
          boost::asio::ip::tcp,
#endif
          INTERFACE_BUFFER_LEN, INTERFACE_TIMEOUT_SECS>
{
    public:
        interface_client();

        void check(const std::string &url, const content_rule &rule, query_result &qr);

    private:
        enum {
            RESPONSE_CODE_OK = 0x0000,
            RESPONSE_CODE_LICENSE_EXPIRED = 0x0001,
            RESPONSE_CODE_ERROR = 0x0002
        };

        struct request_header_t
        {
            uint16_t magic;
            uint16_t version;
            uint32_t payload_len;
        } __attribute__((__packed__));

        struct response_header_t
        {
            uint16_t magic;
            uint16_t version;
            uint16_t response_code;
            uint32_t payload_len;
        } __attribute__((__packed__));

        extension_filter m_ext;

#ifdef INTERFACE_USING_LOCAL_SOCKET
        const boost::asio::local::stream_protocol::endpoint &endpoint() const
#else
        const boost::asio::ip::tcp::endpoint &endpoint() const
#endif
        {
            return g_config_manager.get_interface_endpoint();
        }

        template<typename F>
        bool check_custom(const uint8_t *selected_bitset,
                const uint8_t *bitset, size_t bitset_len, F f);
};

#endif
