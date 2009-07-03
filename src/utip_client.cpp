#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>
#include <iostream>
#include <string>

#include "config.hpp"
#include "config_manager.hpp"
#include "logger.hpp"
#include "processed_access.hpp"
#include "utip_client.hpp"

utip_client::utip_client(const boost::asio::ip::tcp::endpoint &endpoint)
    : tcp_client(UTIP_RECV_BUFFER_LEN, UTIP_TIMEOUT_SECS)
{
    optional_ec_t ec;
    connect(ec, endpoint);
    if (ec && *ec)
        LOG_WARN("Utip connection error: %s", ec->message().c_str());
}

void utip_client::resolve(processed_access &pa)
{
    optional_ec_t ec;

    if (!is_connected()) {
        connect(ec, g_config_manager.get_utip_endpoint());
        if (ec && *ec) {
            LOG_WARN("Utip connection error: %s", ec->message().c_str());
            return;
        }
    }

    write(ec, pa.get_src_address().to_string() + "\n");
    if (ec && *ec) {
        LOG_WARN("Utip write error: %s", ec->message().c_str());
        disconnect();
        return;
    }

    streambuf_.consume(streambuf_.size());
    read(ec, '\0');
    if (ec && *ec) {
        LOG_WARN("Utip read error: %s", ec->message().c_str());
        disconnect();
        return;
    }

    std::istream in(&streambuf_);
    std::string user;
    in >> user;
    if (!user.empty()) {
        user = user.substr(0, user.size() - 1);
        if (!user.empty() && user != "-")
            pa.set_src_user(user);
    }
}
