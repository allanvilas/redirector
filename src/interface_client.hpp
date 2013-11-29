#ifndef INTERFACE_CLIENT_HPP
#define INTERFACE_CLIENT_HPP

#include <boost/asio.hpp>
#include <boost/scoped_ptr.hpp>

#include "config.hpp"
#include "stream_interface_connector.hpp"

class interface_client
{
    public:
        interface_client();

        void check(const std::string &url, const content_rule &rule, query_result &qr);

    private:
        boost::asio::ip::tcp::endpoint resolve_address(const std::string &address, uint16_t port);

        bool m_did_set_endpoints;
#ifdef INTERFACE_USING_LOCAL_SOCKET
        boost::scoped_ptr<local_interface_connector> m_local_interface;
#else
        boost::scoped_ptr<tcp_interface_connector> m_local_interface;
#endif
        boost::scoped_ptr<tcp_interface_connector> m_remote_interface;
};

#endif
