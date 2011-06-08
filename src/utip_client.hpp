#ifndef UTIP_CLIENT_HPP
#define UTIP_CLIENT_HPP

#include <boost/asio.hpp>

#include "config.hpp"
#include "processed_access.hpp"
#include "stream_connector.hpp"

class utip_client
    : private stream_connector<boost::asio::local::stream_protocol, UTIP_BUFFER_LEN, UTIP_TIMEOUT_SECS>
{
    public:
        utip_client();

        void resolve(processed_access &pa);

    private:
        const boost::asio::local::stream_protocol::endpoint &endpoint() const
        {
            return m_endpoint;
        }

        boost::asio::local::stream_protocol::endpoint m_endpoint;
};

#endif
