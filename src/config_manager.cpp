#include <boost/lexical_cast.hpp>
#include <stdexcept>

#include "config_manager.hpp"
#include "config_reader.hpp"
#include "logger.hpp"
#include "tokenizer.hpp"

config_manager g_config_manager;

void config_manager::load(const std::string &filename)
{
    config_reader cr;
    cr.load(filename);

    // SERVERNAME
    cr.get<std::string>(local_iface_addr_, "servername");
#ifdef INTERFACE_USING_LOCAL_SOCKET
    if (local_iface_addr_.empty())
        throw std::runtime_error("The local interface socket was not defined");
#else
    if (local_iface_addr_.empty()) {
        local_iface_addr_ = "127.0.0.1";
        local_iface_port_ = INTERFACE_PORT;
    }
    else {
        parse_address(local_iface_addr_, local_iface_port_, INTERFACE_PORT);
    }
#endif

    // REMOTESERVERNAME
    cr.get<std::string>(remote_iface_addr_, "remoteservername");
    if (remote_iface_addr_.empty()) {
        using_remote_iface_ = false;
    }
    else {
        parse_address(remote_iface_addr_, remote_iface_port_, INTERFACE_PORT);
        using_remote_iface_ = true;
    }

    // DCAGENT
    cr.get<std::string>(utip_addr_, "dcagent");
    using_utip_ = !utip_addr_.empty() && utip_addr_ != "none";

    // SUBNETLOCKDOWN
    if (!cr.get<bool>(using_subnet_lockdown_, "subnetlockdown"))
        using_subnet_lockdown_ = false;

    // TRAFFICQUOTAS
    if (!cr.get<bool>(using_traffic_quotas_, "trafficquotas"))
        using_traffic_quotas_ = false;

    // TIMEQUOTAS
    if (!cr.get<bool>(using_time_quotas_, "timequotas"))
        using_time_quotas_ = false;

    // BLOCKPAGE
    cr.get<std::string>(block_page_, "blockpage");
    if (block_page_.empty())
        throw std::runtime_error("The block page was not defined");

    // CUSTOMBLOCKPAGES
    if (!cr.get<bool>(using_custom_block_pages_, "customblockpages"))
        using_custom_block_pages_ = false;

    // LICENSEPAGE
    cr.get<std::string>(license_page_, "licensepage");
    if (license_page_.empty()) {
        LOGGER_LOG_WARN("The license page was not defined, using the block page");
        license_page_ = block_page_;
    }

    // ERRORPAGE
    cr.get<std::string>(error_page_, "errorpage");
    if (error_page_.empty()) {
        LOGGER_LOG_WARN("The error page was not defined, using the block page");
        error_page_ = block_page_;
    }

    // SKIPPEDPREFIXES
    std::string prefixes;
    cr.get<std::string>(prefixes, "skippedprefixes");
    tokenizer::tokenize(prefixes, skipped_prefixes_);
}

void config_manager::parse_address(std::string &address, uint16_t &port_out, uint16_t default_port)
{
    std::string::size_type colon = address.find(':');
    if (colon == std::string::npos || colon == address.size() - 1) {
        port_out = default_port;
    }
    else {
        port_out = boost::lexical_cast<uint16_t>(address.substr(0, colon));
        address = address.substr(colon + 1);
    }
}
