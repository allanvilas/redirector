#include <boost/system/error_code.hpp>
#include <arpa/inet.h>
#include <cstring>
#include <string>

#include "config_manager.hpp"
#include "logger.hpp"
#include "utip_client.hpp"
#include "utip_headers.hpp"
#include "utip.pb.h"

utip_client::utip_client()
{
    m_endpoint.path(g_config_manager.get_utip_addr());
    boost::system::error_code ec;
    connect(ec);
    if (ec)
        LOGGER_LOG_WARN("Utip connection error: %s", ec.message().c_str());
}

void utip_client::resolve(processed_access &pa)
{
    // Try to connect if we aren't connected already
    boost::system::error_code ec;
    reconnect_if_needed(ec);
    if (ec) {
        LOGGER_LOG_WARN("Utip connection error: %s", ec.message().c_str());
        return;
    }

    // Prepare the payload
    QueryRequest request;
    request.set_wants_groups(true);
    request.add_address(pa.get_src_address().to_ulong());

    // Copy it to the buffer
    std::string string_buffer;
    request.SerializeToString(&string_buffer);
    memcpy(&m_buffer[sizeof(utip_request_header)], string_buffer.c_str(), string_buffer.size());

    // Prepare the header
    utip_request_header *req_h = reinterpret_cast<utip_request_header *>(&m_buffer[0]);
    req_h->message_type = htons(UtipMessageTypeQuery);
    req_h->payload_size = htonl(string_buffer.size());

    // Send the request
    write_all(sizeof(utip_request_header) + string_buffer.size(), ec);
    if (ec) {
        LOGGER_LOG_WARN("Utip write error: %s", ec.message().c_str());
        disconnect();
        return;
    }

    // Read the response header
    utip_response_header res_h;
    read_into(res_h, ec);
    if (ec) {
        LOGGER_LOG_WARN("Utip read error: %s", ec.message().c_str());
        disconnect();
        return;
    }

    // Validate the payload length
    uint32_t payload_size = ntohl(res_h.payload_size);
    if (payload_size > UTIP_BUFFER_LEN) {
        LOGGER_LOG_WARN("Utip read error: Response payload is too long");
        disconnect();
        return;
    }

    // Read the payload
    read_all(payload_size, ec);
    if (ec) {
        LOGGER_LOG_WARN("Utip read error: %s", ec.message().c_str());
        disconnect();
        return;
    }

    // Parse it
    QueryResponse response;
    string_buffer.assign(reinterpret_cast<const char *>(&m_buffer[0]), payload_size);
    if (!response.ParseFromString(string_buffer)) {
        LOGGER_LOG_WARN("Utip read error: Unable to parse server response");
        disconnect();
        return;
    }

    // Check the response status
    if (response.status() != ResponseStatusOK) {
        LOGGER_LOG_WARN("Utip read error: Server response status is not OK");
        disconnect();
        return;
    }

    // More validation
    if (response.user_size() != 1 || response.group_size() != 1) {
        LOGGER_LOG_WARN("Utip read error: Malformed server response");
        disconnect();
        return;
    }

    // Assign the user and group
    if (!response.user(0).empty()) {
        pa.set_src_user(response.user(0));
        if (!response.group(0).empty())
            pa.add_src_group(response.group(0));
    }
}
