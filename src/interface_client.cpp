#include "config_manager.hpp"
#include "interface_client.hpp"

interface_client::interface_client()
{
    m_local_interface.reset(new local_interface_connector());
    m_local_interface->set_endpoint(g_config_manager.get_local_interface_endpoint());
    if (g_config_manager.is_using_remote_interface()) {
        m_local_interface->set_task(interface_connector::TASK_CHECK_LOCAL_LISTS);
        m_remote_interface.reset(new tcp_interface_connector());
        m_remote_interface->set_endpoint(g_config_manager.get_remote_interface_endpoint());
        m_remote_interface->set_task(interface_connector::TASK_CHECK_CONTENT_LISTS);
    }
    else {
        m_local_interface->set_task(interface_connector::TASK_CHECK_ALL);
    }
}

void interface_client::check(const std::string &url, const content_rule &rule, query_result &qr)
{
    if (g_config_manager.is_using_remote_interface())
        m_remote_interface->check(url, rule, qr);
    m_local_interface->check(url, rule, qr);
}
