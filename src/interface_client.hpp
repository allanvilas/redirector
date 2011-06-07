#ifndef INTERFACE_CLIENT_HPP
#define INTERFACE_CLIENT_HPP

#include <memory>

#include "config.hpp"
#include "stream_interface_connector.hpp"

class interface_client
{
    public:
        interface_client();

        void check(const std::string &url, const content_rule &rule, query_result &qr);

    private:
        std::auto_ptr<local_interface_connector> m_local_interface;
        std::auto_ptr<tcp_interface_connector> m_remote_interface;
};

#endif
