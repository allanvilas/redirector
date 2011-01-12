#ifndef MESSAGE_HEADERS_HPP
#define MESSAGE_HEADERS_HPP

enum UtipMessageType {
    UtipMessageTypeQuery = 0,
    UtipMessageTypeDump,
    UtipMessageTypeUpdate,
    UtipMessageTypeDelete
};

struct utip_request_header {
    uint16_t message_type;
    uint32_t payload_size;
} __attribute__((__packed__));

struct utip_response_header {
    uint32_t payload_size;
} __attribute__((__packed__));

#endif
