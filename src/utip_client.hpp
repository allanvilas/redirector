#ifndef UTIP_CLIENT_HPP
#define UTIP_CLIENT_HPP

#include <boost/asio.hpp>

#include "config.hpp"
#include "message_client_helper.hpp"
#include "processed_access.hpp"
#include "tcp_client.hpp"

class connection_manager;

class utip_client
    : private message_client_helper<
          tcp_client<UTIP_RECV_BUFFER_LEN, UTIP_TIMEOUT_SECS> >
{
    public:
        utip_client(connection_manager *manager,
                boost::asio::io_service &io_service,
                boost::asio::ip::tcp::endpoint endpoint);

        void resolve(processed_access &pa);

    private:
        connection_manager *manager_;
        processed_access *pa_;

        boost::asio::ip::tcp::endpoint endpoint_;

        void message_callback(const boost::system::error_code &error,
                const char *message, size_t message_len);
        void connect_callback(const boost::system::error_code &error);
        void write_callback(const boost::system::error_code &error);
        void timer_callback(const boost::system::error_code &error);
};

#endif
