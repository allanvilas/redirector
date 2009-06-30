#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>
#include <string>

#include "config.hpp"
#include "logger.hpp"
#include "tcp_client.hpp"
#include "utip_client.hpp"

utip_client::utip_client(boost::asio::io_service &io_service,
        const std::string &address, unsigned short port)
    : message_client_helper<
          tcp_client<UTIP_RECV_BUFFER_LEN, UTIP_TIMEOUT_SECS> >(io_service),
      endpoint_(boost::asio::ip::tcp::endpoint(
                boost::asio::ip::address::from_string(address), port))
{
    connect(endpoint_);
}

void utip_client::resolve(processed_access &pa)
{
    pa_ = &pa;

    if (!socket().is_open())
        connect(endpoint_);
    write(pa.get_src_address().to_string() + "\n");
}

void utip_client::message_callback(const boost::system::error_code &error,
        const char *message, size_t message_len)
{
    if (message_len && (message_len != 1 || message[0] != '-'))
        pa_->set_src_user(std::string(message, message_len));
}
