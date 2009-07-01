#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>
#include <string>

#include "config.hpp"
#include "connection_manager.hpp"
#include "logger.hpp"
#include "tcp_client.hpp"
#include "utip_client.hpp"

utip_client::utip_client(
        connection_manager *manager,
        boost::asio::io_service &io_service,
        boost::asio::ip::tcp::endpoint endpoint)
    : message_client_helper<
          tcp_client<UTIP_RECV_BUFFER_LEN, UTIP_TIMEOUT_SECS> >(io_service),
      manager_(manager),
      endpoint_(endpoint_)
{
    connect(endpoint_);
}

void utip_client::resolve(processed_access &pa)
{
    pa_ = &pa;

    if (!socket().is_open())
        connect(endpoint_);
}

void utip_client::message_callback(const boost::system::error_code &error,
        const char *message, size_t message_len)
{
    if (error) {
        LOG_WARN("Utip message error: %s", error.message().c_str());
        close();
    }
    else if (message_len && (message_len != 1 || message[0] != '-')) {
        pa_->set_src_user(std::string(message, message_len));
    }

    manager_->complete_task();
}

void utip_client::connect_callback(const boost::system::error_code &error)
{
    if (error) {
        LOG_WARN("Utip connection error: %s", error.message().c_str());
        manager_->complete_task();
    }
    else {
        write(pa_->get_src_address().to_string() + "\n");
    }
}

void utip_client::write_callback(const boost::system::error_code &error)
{
    if (error) {
        LOG_WARN("Write error: %s", error.message().c_str());
        close();
        manager_->complete_task();
    }
    else {
        read();
    }
}

void utip_client::timer_callback(const boost::system::error_code &error)
{
    if (error != boost::asio::error::operation_aborted) {
        if (error == boost::asio::error::timed_out)
            LOG_WARN("Connection timed out");
        else
            LOG_WARN("Timer error: %s", error.message().c_str());
        close();
    }

    manager_->complete_task();
}
