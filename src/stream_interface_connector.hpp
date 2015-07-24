#ifndef STREAM_INTERFACE_CONNECTOR_HPP
#define STREAM_INTERFACE_CONNECTOR_HPP

#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>

#include "config.hpp"
#include "interface_connector.hpp"
#include "logger.hpp"
#include "stream_connector.hpp"

template<typename protocol_type>
class stream_interface_connector
    : public interface_connector,
      private stream_connector<protocol_type, INTERFACE_BUFFER_LEN, INTERFACE_TIMEOUT_SECS>
{
    public:
        typedef stream_connector<protocol_type, INTERFACE_BUFFER_LEN, INTERFACE_TIMEOUT_SECS> stream_connector_t;

        void set_endpoint(const typename protocol_type::endpoint &endpoint) { m_endpoint = endpoint; }

        bool last_connect_succeeded() { return stream_connector_t::last_connect_succeeded(); }

    private:
        const typename protocol_type::endpoint &endpoint()
        {
            return m_endpoint;
        }

        request_header_t *get_request_header_buffer()
        {
            return (request_header_t *)&stream_connector_t::m_buffer[0];
        }

        uint8_t *get_request_payload_buffer()
        {
            return &stream_connector_t::m_buffer[sizeof(request_header_t)];
        }

        uint8_t *get_response_payload_buffer()
        {
            return &stream_connector_t::m_buffer[0];
        }

        bool prepare_connector()
        {
            boost::system::error_code ec;
            stream_connector_t::reconnect_if_needed(ec);
            if (ec) {
                LOGGER_LOG_WARN("Interface connection error: %s", ec.message().c_str());
                return false;
            }
            return true;
        }

        bool send_request(size_t payload_idx)
        {
            boost::system::error_code ec;
            stream_connector_t::write_all(sizeof(request_header_t) + payload_idx, ec);
            if (ec) {
                LOGGER_LOG_WARN("Interface write error: %s", ec.message().c_str());
                stream_connector_t::disconnect();
                return false;
            }
            return true;
        }

        bool read_response_header(response_header_t &res_h)
        {
            boost::system::error_code ec;
            stream_connector_t::read_into(res_h, ec);
            if (ec) {
                LOGGER_LOG_WARN("Interface read header error: %s", ec.message().c_str());
                stream_connector_t::disconnect();
                return false;
            }
            return true;
        }

        bool read_response_payload(size_t payload_len)
        {
            boost::system::error_code ec;
            stream_connector_t::read_all(payload_len, ec);
            if (ec) {
                LOGGER_LOG_WARN("Interface read error: %s", ec.message().c_str());
                stream_connector_t::disconnect();
                return false;
            }
            return true;
        }

        const typename protocol_type::endpoint &endpoint() const { return m_endpoint; }

        typename protocol_type::endpoint m_endpoint;
};

typedef stream_interface_connector<boost::asio::ip::tcp> tcp_interface_connector;
typedef stream_interface_connector<boost::asio::local::stream_protocol> local_interface_connector;

#endif
