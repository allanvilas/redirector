#ifndef UTIP_CLIENT_HPP
#define UTIP_CLIENT_HPP

#include <boost/asio.hpp>

#include "config.hpp"
#include "config_manager.hpp"
#include "processed_access.hpp"
#include "stream_client.hpp"

class utip_client
    : private stream_client<boost::asio::local::stream_protocol, UTIP_BUFFER_LEN, UTIP_TIMEOUT_SECS>
{
    public:
        utip_client();

        void resolve(processed_access &pa);

    private:
        enum {
            PACKET_TYPE_PING = 0x0000,
            PACKET_TYPE_AUTH_REQUEST = 0x0001,
            PACKET_TYPE_AUTH_RESPONSE = 0x0002,
            PACKET_TYPE_QUERY = 0x0003,
            PACKET_TYPE_UPDATE = 0x0004,
            PACKET_TYPE_DELETION = 0x0005
        };

        enum {
            RESPONSE_CODE_OK = 0x0000,
            RESPONSE_CODE_AUTH_FAILURE = 0x0001,
            RESPONSE_CODE_ERROR_GENERAL = 0x0002,
            RESPONSE_CODE_ERROR_INVALID_ARGUMENT = 0x0003
        };

        enum {
            KEY_TYPE_IP = 0x0000
        };

        enum {
            VALUE_TYPE_USERNAME = 0x0000,
            VALUE_TYPE_GROUP = 0x0001,
            VALUE_TYPE_ALL_TYPES = 0xffff
        };

        struct request_header_t
        {
            uint16_t magic;
            uint16_t version;
            uint16_t type;
            uint32_t payload_len;
        } __attribute__((__packed__));

        struct response_header_t
        {
            uint16_t magic;
            uint16_t version;
            uint16_t response_code;
            uint32_t payload_len;
        } __attribute__((__packed__));

        const boost::asio::local::stream_protocol::endpoint &endpoint() const
        {
            return g_config_manager.get_utip_endpoint();
        }
};

#endif
