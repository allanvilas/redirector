#include <boost/lexical_cast.hpp>

#include "config.hpp"
#include "config_manager.hpp"
#include "interface_client.hpp"
#include "logger.hpp"

interface_client::interface_client()
    : m_did_set_endpoints(false)
{
#ifdef INTERFACE_USING_LOCAL_SOCKET
    m_local_interface.reset(new local_interface_connector());
#else
    m_local_interface.reset(new tcp_interface_connector());
#endif
    if (g_config_manager.is_using_remote_iface()) {
        m_local_interface->set_task(interface_connector::TASK_CHECK_LOCAL_LISTS);
        m_remote_interface.reset(new tcp_interface_connector());
        m_remote_interface->set_task(interface_connector::TASK_CHECK_CONTENT_LISTS);
    }
    else {
        m_local_interface->set_task(interface_connector::TASK_CHECK_ALL);
    }
}

void interface_client::check(const std::string &url, const content_rule &rule, query_result &qr)
{
    if (!m_did_set_endpoints) {
#ifdef INTERFACE_USING_LOCAL_SOCKET
        m_local_interface->set_endpoint(g_config_manager.get_local_iface_addr());
#else
        m_local_interface->set_endpoint(resolve_address(
                    g_config_manager.get_local_iface_addr(),
                    g_config_manager.get_local_iface_port()));
#endif
        if (g_config_manager.is_using_remote_iface()) {
            m_remote_interface->set_endpoint(resolve_address(
                        g_config_manager.get_remote_iface_addr(),
                        g_config_manager.get_remote_iface_port()));
        }
        m_did_set_endpoints = true;
    }

    if (g_config_manager.is_using_remote_iface()) {
        m_remote_interface->check(url, rule, qr);
    }

    // Retry exatcly once (on network error) if last connection to interface succeeded.
    // Sometimes the connection just goes idle and there's no need to send an error.
    bool retry = true;
    while (true) {
        m_local_interface->check(url, rule, qr);
        if (qr.result() == query_result::ERROR_COMMUNICATION && retry &&
                m_local_interface->last_connect_succeeded()){
            retry = false;
            continue;
        }
        break;
    }
}

boost::asio::ip::tcp::endpoint interface_client::resolve_address(const std::string &address, uint16_t port)
{
    using boost::asio::ip::tcp;
    boost::asio::io_service io_service;
    tcp::resolver resolver(io_service);
    tcp::resolver::query query(tcp::v4(), address, boost::lexical_cast<std::string>(port));
    tcp::endpoint ep = *resolver.resolve(query);
    return ep;
}
