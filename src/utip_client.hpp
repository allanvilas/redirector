#ifndef UTIP_CLIENT_HPP
#define UTIP_CLIENT_HPP

#include <boost/asio.hpp>

#include "processed_access.hpp"
#include "tcp_client.hpp"

class utip_client : private tcp_client
{
    public:
        utip_client(const boost::asio::ip::tcp::endpoint &endpoint);

        void resolve(processed_access &pa);
};

#endif
