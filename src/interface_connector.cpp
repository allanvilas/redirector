#include <boost/bind.hpp>
#include <cassert>
#include <cstring>

#include "config.hpp"
#include "logger.hpp"
#include "interface_connector.hpp"

void interface_connector::check(const std::string &url, const content_rule &rule, query_result &qr)
{
    assert(!url.empty());

    // Prapare the derived classes
    if (!prepare_connector()) {
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Prepare the packet payload
    uint8_t *payload = get_request_payload_buffer();
    *reinterpret_cast<uint16_t *>(payload) = 0;
    size_t payload_idx = 2;

    // Add the base lists
    size_t num_base_bytes = interface_categories::NUM_CATEGORIES / 8;
    *reinterpret_cast<uint16_t *>(&payload[payload_idx]) = htons(num_base_bytes);
    switch (m_task) {
        default:
            assert(false);
        case TASK_CHECK_ALL:
#ifdef LOG_NO_MATCH_CATEGORIES
            memcpy(&payload[payload_idx + 2], &rule.get_base_cats().get_all_cats()[0], num_base_bytes);
#else
            memcpy(&payload[payload_idx + 2], &rule.get_base_cats().get_cats()[0], num_base_bytes);
#endif
            break;
        case TASK_CHECK_CONTENT_LISTS:
#ifdef LOG_NO_MATCH_CATEGORIES
            memcpy(&payload[payload_idx + 2], &rule.get_base_cats().get_all_content_cats()[0], num_base_bytes);
#else
            memcpy(&payload[payload_idx + 2], &rule.get_base_cats().get_content_cats()[0], num_base_bytes);
#endif
            break;
        case TASK_CHECK_LOCAL_LISTS:
            memcpy(&payload[payload_idx + 2], &rule.get_base_cats().get_local_cats()[0], num_base_bytes);
            break;
    }
    payload_idx += 2 + num_base_bytes;

    // Add the custom lists
    size_t num_custom_bytes = 0;
    if (m_task != TASK_CHECK_CONTENT_LISTS) {
        num_custom_bytes = INTERFACE_MAX_CUSTOM_LISTS / 8;
        memcpy(&payload[payload_idx + 2], &rule.get_mixed_custom(), num_custom_bytes);
    }
    reinterpret_cast<uint16_t *>(&payload[payload_idx])[0] = htons(num_custom_bytes);
    payload_idx += 2 + num_custom_bytes;

    // Add the URL
    *reinterpret_cast<uint16_t *>(&payload[payload_idx]) = htons(url.size());
    memcpy(&payload[payload_idx + 2], url.c_str(), url.size());
    payload_idx += 2 + url.size();

    // Prepare the packet header
    request_header_t *req_h = get_request_header_buffer();
    req_h->magic = htons(INTERFACE_REQUEST_MAGIC);
    req_h->version = htons(INTERFACE_PROTOCOL_VERSION);
    req_h->payload_len = htonl(payload_idx);

    // Send the request
    if (!send_request(payload_idx)) {
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Read the response header
    response_header_t res_h;
    if (!read_response_header(res_h)) {
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Check the magic number
    if (res_h.magic != htons(INTERFACE_RESPONSE_MAGIC)) {
        LOGGER_LOG_WARN("Interface read error: Bad response magic");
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
            LOGGER_LOG_WARN("Interface read error: Unknown response code");
        case RESPONSE_CODE_ERROR:
            qr.configure(query_result::ERROR_GENERAL);
            return;
    }

    // Validate the payload length
    size_t payload_len = ntohl(res_h.payload_len);
    if (payload_len < 6) {
        LOGGER_LOG_WARN("Interface read error: Payload is too short");
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }
    else if (payload_len > INTERFACE_BUFFER_LEN) {
        LOGGER_LOG_WARN("Interface read error: Payload is too long");
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Read the payload
    if (!read_response_payload(payload_len)) {
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    uint8_t *response_payload = get_response_payload_buffer();
    size_t idx;

#define GET_UINT16(offset) ntohs(*reinterpret_cast<uint16_t *>(&response_payload[offset]))

    // Find the options bitset
    uint16_t options_len = GET_UINT16(0);
    if ((idx = 2 + options_len) > payload_len) {
        LOGGER_LOG_WARN("Interface read error: Options bitset is too big");
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Find the categories bitset
    uint16_t cats_len = GET_UINT16(idx);
    if ((idx += 2 + cats_len) > payload_len) {
        LOGGER_LOG_WARN("Interface read error: Categories bitset is too big");
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    // Find the custom lists bitset
    uint16_t custom_len = GET_UINT16(idx);
    if (idx + 2 + custom_len > payload_len) {
        LOGGER_LOG_WARN("Interface read error: Custom bitset is too big");
        qr.configure(query_result::ERROR_COMMUNICATION);
        return;
    }

    const interface_categories &bcats = rule.get_base_cats();

    // Calculate the initial veredict based on the interface response
    bool will_block = false;
    if (m_task == TASK_CHECK_LOCAL_LISTS) {
        will_block = qr.result() != query_result::ALLOWED_NO_MATCH;
    }
    else {
        if (cats_len) {
            uint8_t *cats_bitset = &response_payload[2 + options_len + 2];
            will_block = bcats.intersects(cats_bitset, cats_len, qr);
        }
        else {
            qr.configure(query_result::ALLOWED_NO_MATCH);
        }
        if (m_task == TASK_CHECK_CONTENT_LISTS)
            return;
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
        uint8_t *cats_bitset = &response_payload[2 + options_len + 2];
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
        uint8_t *custom_bitset = &response_payload[2 + options_len + 2 + cats_len + 2];
        if (!will_block) {
            will_block = check_custom(&rule.get_blocked_custom()[0], custom_bitset,
                    custom_len, boost::bind(&query_result::configure_index, &qr,
                        query_result::BLOCKED_CUSTOM_LIST, _1));
        }
        if (will_block) {
            check_custom(&rule.get_allowed_custom()[0], custom_bitset,
                    custom_len, boost::bind(&query_result::configure_index, &qr,
                        query_result::ALLOWED_CUSTOM_LIST, _1));
        }
    }
}

template<typename F>
inline bool interface_connector::check_custom(const uint8_t *selected_bitset,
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
