#include <boost/system/error_code.hpp>
#include <arpa/inet.h>
#include <string>

#include "config.hpp"
#include "config_manager.hpp"
#include "logger.hpp"
#include "processed_access.hpp"
#include "utip_client.hpp"

utip_client::utip_client()
{
    boost::system::error_code ec;
    connect(ec);
    if (ec)
        LOG_WARN("Utip connection error: %s", ec.message().c_str());
}

void utip_client::resolve(processed_access &pa)
{
    // Try to connect if we aren't connected already
    boost::system::error_code ec;
    reconnect_if_needed(ec);
    if (ec) {
        LOG_WARN("Utip connection error: %s", ec.message().c_str());
        return;
    }

#define SET_UINT16(x, y) (*reinterpret_cast<uint16_t *>(&payload[x]) = htons(y))
#define SET_UINT32(x, y) (*reinterpret_cast<uint32_t *>(&payload[x]) = htonl(y))

    // Prepare the packet payload
    uint8_t *payload = &m_buffer[sizeof(request_header_t)];
    SET_UINT16(0, KEY_TYPE_IP);
    SET_UINT16(2, 4);
    SET_UINT32(4, pa.get_src_address().to_ulong());
    SET_UINT16(8, 2);
    SET_UINT16(10, VALUE_TYPE_USERNAME);
    SET_UINT16(12, VALUE_TYPE_GROUP);

    // Prepare the packet header
    request_header_t *req_h = reinterpret_cast<request_header_t *>(&m_buffer[0]);
    req_h->magic = htons(UTIP_REQUEST_MAGIC);
    req_h->version = htons(UTIP_PROTOCOL_VERSION);
    req_h->type = htons(PACKET_TYPE_QUERY);
    req_h->payload_len = htonl(14);

    // Send the request
    write_all(sizeof(request_header_t) + 14, ec);
    if (ec) {
        LOG_WARN("Utip write error: %s", ec.message().c_str());
        disconnect();
        return;
    }

    // Read the response header
    response_header_t res_h;
    read_into(res_h, ec);
    if (ec) {
        LOG_WARN("Utip read error: %s", ec.message().c_str());
        disconnect();
        return;
    }

    // Check the magic number
    if (res_h.magic != htons(UTIP_RESPONSE_MAGIC)) {
        LOG_WARN("Utip read error: Bad response magic");
        disconnect();
        return;
    }

    // Check the response code
    if (res_h.response_code != htons(RESPONSE_CODE_OK)) {
        LOG_WARN("Utip read error: Protocol mismatch or server-side error");
        disconnect();
        return;
    }

    // Validate the payload length
    size_t payload_len = ntohl(res_h.payload_len);
    if (payload_len < 2) {
        LOG_WARN("Utip read error: Payload is too short");
        disconnect();
        return;
    }
    else if (payload_len > UTIP_BUFFER_LEN) {
        LOG_WARN("Utip read error: Payload is too long");
        disconnect();
        return;
    }

    // Read the payload
    read_all(payload_len, ec);
    if (ec) {
        LOG_WARN("Utip read error: %s", ec.message().c_str());
        disconnect();
        return;
    }

#define GET_UINT16(offset) ntohs(*reinterpret_cast<uint16_t *>(&m_buffer[offset]))

    // Check if we have a match
    uint16_t num_values = GET_UINT16(0);
    if (num_values == 0)
        return;

    // Read and interpret the values
    size_t payload_idx = 2;
    for (uint16_t i = 0; i < num_values; ++i) {
        if (payload_idx + 5 > payload_len) {
            LOG_WARN("Utip read error: Payload is too short");
            disconnect();
            return;
        }

        uint16_t value_type = GET_UINT16(payload_idx); payload_idx += 2;
        uint16_t value_len = GET_UINT16(payload_idx); payload_idx += 2;
        if (payload_idx + value_len > payload_len) {
            LOG_WARN("Utip read error: Payload is too short");
            disconnect();
            return;
        }

        switch (value_type)
        {
            case VALUE_TYPE_USERNAME: {
                std::string username;
                username.assign(reinterpret_cast<char *>(&m_buffer[payload_idx]), value_len);
                pa.set_src_user(username);
                break;
            }
            case VALUE_TYPE_GROUP: {
                std::string group;
                group.assign(reinterpret_cast<char *>(&m_buffer[payload_idx]), value_len);
                pa.add_src_group(group);
                break;
            }
            default:
                LOG_WARN("Utip read error: Payload contains unknown value type");
                disconnect();
                return;
        }
        payload_idx += value_len;
    }

    // Make sure the payload size matches
    if (payload_idx != payload_len) {
        LOG_WARN("Utip read error: Payload is bigger than values");
        disconnect();
        return;
    }
}
