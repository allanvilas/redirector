#ifndef INTERFACE_CONNECTOR_HPP
#define INTERFACE_CONNECTOR_HPP

#include <string>

#include "content_rule.hpp"
#include "query_result.hpp"

class interface_connector
{
    public:
        enum task_type {
            TASK_CHECK_ALL,
            TASK_CHECK_CONTENT_LISTS,
            TASK_CHECK_LOCAL_LISTS
        };

        virtual ~interface_connector() {}

        void check(const std::string &url, const content_rule &rule, query_result &qr);

        task_type task() const { return m_task; }
        void set_task(task_type t) { m_task = t; }

    protected:
        struct request_header_t {
            uint16_t magic;
            uint16_t version;
            uint32_t payload_len;
        } __attribute__((__packed__));

        struct response_header_t {
            uint16_t magic;
            uint16_t version;
            uint16_t response_code;
            uint32_t payload_len;
        } __attribute__((__packed__));

    private:
        enum {
            RESPONSE_CODE_OK = 0x0000,
            RESPONSE_CODE_LICENSE_EXPIRED = 0x0001,
            RESPONSE_CODE_ERROR = 0x0002
        };

        virtual request_header_t *get_request_header_buffer() = 0;
        virtual uint8_t *get_request_payload_buffer() = 0;
        virtual uint8_t *get_response_payload_buffer() = 0;

        virtual bool prepare_connector() = 0;
        virtual bool send_request(size_t payload_idx) = 0;
        virtual bool read_response_header(response_header_t &res_h) = 0;
        virtual bool read_response_payload(size_t payload_len) = 0;

        template<typename F>
        bool check_custom(const uint8_t *selected_bitset,
                const uint8_t *bitset, size_t bitset_len, F f);

        task_type m_task;
};

#endif
