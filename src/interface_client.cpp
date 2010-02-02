#include <boost/system/error_code.hpp>
#include <arpa/inet.h>
#include <boost/bind.hpp>
#include <cassert>
#include <cstring>
#include <string>

#include "config.hpp"
#include "content_rule.hpp"
#include "logger.hpp"
#include "interface_client.hpp"
#include "interface_categories.hpp"
#include "query_result.hpp"

interface_client::interface_client()
{
    boost::system::error_code ec;
    connect(ec);
    if (ec)
        LOG_WARN("Interface connection error: %s", ec.message().c_str());
}

void interface_client::check(const std::string &url, const content_rule &rule, query_result &qr)
{
    assert(!url.empty());

    // Try to connect if we aren't connected already
    boost::system::error_code ec;
    reconnect_if_needed(ec);
    if (ec) {
        LOG_WARN("Interface connection error: %s", ec.message().c_str());
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Prepare the packet payload
    uint8_t *payload = &m_buffer[sizeof(request_header_t)];
    *reinterpret_cast<uint16_t *>(payload) = 0;
    size_t payload_idx = 2;

    // Add the base lists
    size_t num_base_bytes = interface_categories::NUM_CATEGORIES / 8;
    *reinterpret_cast<uint16_t *>(&payload[payload_idx]) = htons(num_base_bytes);
    memcpy(&payload[payload_idx + 2], &rule.get_base_cats().get_cats()[0], num_base_bytes);
    payload_idx += 2 + num_base_bytes;

    // Add the custom lists
    size_t num_custom_bytes = INTERFACE_MAX_CUSTOM_LISTS / 8;
    reinterpret_cast<uint16_t *>(&payload[payload_idx])[0] = htons(num_custom_bytes);
    memcpy(&payload[payload_idx + 2], &rule.get_mixed_custom(), num_custom_bytes);
    payload_idx += 2 + num_custom_bytes;

    // Add the URL
    *reinterpret_cast<uint16_t *>(&payload[payload_idx]) = htons(url.size());
    memcpy(&payload[payload_idx + 2], url.c_str(), url.size());
    payload_idx += 2 + url.size();

    // Prepare the packet header
    request_header_t *req_h = reinterpret_cast<request_header_t *>(&m_buffer[0]);
    req_h->magic = htons(INTERFACE_REQUEST_MAGIC);
    req_h->version = htons(INTERFACE_PROTOCOL_VERSION);
    req_h->payload_len = htonl(payload_idx);

    // Send the request
    write_all(sizeof(request_header_t) + payload_idx, ec);
    if (ec) {
        LOG_WARN("Interface write error: %s", ec.message().c_str());
        disconnect();
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Read the response header
    response_header_t res_h;
    read_into(res_h, ec);
    if (ec) {
        LOG_WARN("Interface read error: %s", ec.message().c_str());
        disconnect();
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Check the magic number
    if (res_h.magic != htons(INTERFACE_RESPONSE_MAGIC)) {
        LOG_WARN("Interface read error: Bad response magic");
        disconnect();
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Check the response code
    switch (ntohs(res_h.response_code))
    {
        case RESPONSE_CODE_OK:
            break;

        case RESPONSE_CODE_LICENSE_EXPIRED:
            qr.configure(query_result::ERROR_LICENSE);
            return;

        default:
            LOG_WARN("Interface read error: Unknown response code");
            disconnect();
        case RESPONSE_CODE_ERROR:
            qr.configure(query_result::ERROR_GENERAL);
            return;
    }

    // Validate the payload length
    size_t payload_len = ntohl(res_h.payload_len);
    if (payload_len < 6) {
        LOG_WARN("Interface read error: Payload is too short");
        disconnect();
        qr.configure(query_result::ERROR_COMMUNICATION);
    }
    else if (payload_len > INTERFACE_BUFFER_LEN) {
        LOG_WARN("Interface read error: Payload is too long");
        disconnect();
        qr.configure(query_result::ERROR_COMMUNICATION);
    }

    // Read the payload
    read_all(payload_len, ec);
    if (ec) {
        LOG_WARN("Interface read error: %s", ec.message().c_str());
        disconnect();
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

#define GET_UINT16(offset) ntohs(*reinterpret_cast<uint16_t *>(&m_buffer[offset]))

    size_t idx;

    // Find the options bitset
    uint16_t options_len = GET_UINT16(0);
    if ((idx = 2 + options_len) > payload_len) {
        LOG_WARN("Interface read error: Options bitset is too big");
        disconnect();
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Find the categories bitset
    uint16_t cats_len = GET_UINT16(idx);
    if ((idx += 2 + cats_len) > payload_len) {
        LOG_WARN("Interface read error: Categories bitset is too big");
        disconnect();
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Find the custom lists bitset
    uint16_t custom_len = GET_UINT16(idx);
    if (idx + 2 + custom_len > payload_len) {
        LOG_WARN("Interface read error: Custom bitset is too big");
        disconnect();
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    const interface_categories &bcats = rule.get_base_cats();

    // Calculate the initial veredict based on the interface response
    bool will_block = false;
    if (cats_len) {
        uint8_t *cats_bitset = &m_buffer[2 + options_len + 2];
        will_block = bcats.intersects(cats_bitset, cats_len, qr);
    }
    else {
        qr.configure(query_result::ALLOWED_NO_MATCH);
    }

    // Check for extension block
    if (!will_block && m_ext.load(url)) {
        if ((bcats.is_binary_ext_blocked() && m_ext.is_binary())
                || (bcats.is_audio_ext_blocked() && m_ext.is_audio())
                || (bcats.is_video_ext_blocked() && m_ext.is_video())) {
            qr.configure(query_result::BLOCKED_EXTENSION);
            will_block = true;
        }
    }

    // Check the block and allow all rules (they're mutually exclusive, their
    // representation in the bitset is misleading)
    if (will_block && bcats.is_all_allowed()) {
        qr.configure(query_result::ALLOWED_ALL_ALLOWED);
        will_block = false;
    }
    else if (!will_block && bcats.is_all_blocked()) {
        qr.configure(query_result::BLOCKED_ALL_BLOCKED);
        will_block = true;
    }

    // Check the black and white lists
    if (cats_len) {
        uint8_t *cats_bitset = &m_buffer[2 + options_len + 2];
        if (!will_block && bcats.is_blacklist_set(cats_bitset, cats_len)) {
            qr.configure(query_result::BLOCKED_BLACKLIST);
            will_block = true;
        }
        if (will_block && bcats.is_whitelist_set(cats_bitset, cats_len)) {
            qr.configure(query_result::ALLOWED_WHITELIST);
            will_block = false;
        }
    }

    // Check the blocked and allowed custom lists
    if (custom_len) {
        uint8_t *custom_bitset = &m_buffer[2 + options_len + 2 + cats_len + 2];
        if (!will_block) {
            will_block = check_custom(&rule.get_blocked_custom()[0], custom_bitset,
                    custom_len, boost::bind(&query_result::configure_index, &qr,
                        query_result::ALLOWED_CUSTOM_LIST, _1));
        }
        if (will_block) {
            will_block = !check_custom(&rule.get_allowed_custom()[0], custom_bitset,
                    custom_len, boost::bind(&query_result::configure_index, &qr,
                        query_result::ALLOWED_CUSTOM_LIST, _1));
        }
    }
}

template<typename F>
inline bool interface_client::check_custom(const uint8_t *selected_bitset,
                                           const uint8_t *bitset,
                                           size_t bitset_len,
                                           F f)
{
    bool matched = false;
    size_t list_idx = 0;
    for (size_t byte = 0; byte < INTERFACE_MAX_CUSTOM_LISTS / 8 && byte < bitset_len; ++byte) {
        for (int bit = 0x01; bit != 0x100; bit <<= 1) {
            if ((selected_bitset[byte] & bit) && (bitset[byte] & bit)) {
                f(list_idx);
                matched = true;
            }
            ++list_idx;
        }
    }

    return matched;
}
