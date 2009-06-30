#ifndef UTIP_CONNECTION_HPP
#define UTIP_CONNECITON_HPP

#include <boost/asio.hpp>
#include <string>

#include "config.hpp"
#include "message_client_helper.hpp"
#include "processed_access.hpp"
#include "tcp_client.hpp"

class utip_client
    : private message_client_helper<
          tcp_client<UTIP_RECV_BUFFER_LEN, UTIP_TIMEOUT_SECS> >
{
    public:
        utip_client(boost::asio::io_service &io_service,
                const std::string &address, unsigned short port);

        void resolve(processed_access &pa);

    private:
        processed_access *pa_;

        boost::asio::ip::tcp::endpoint endpoint_;

        void message_callback(const boost::system::error_code &error,
                const char *message, size_t message_len);
};

#endif
