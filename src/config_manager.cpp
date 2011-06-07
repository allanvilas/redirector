#include <boost/lexical_cast.hpp>
#include <stdexcept>
#include <string>

#include "config.hpp"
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
    std::string interface_address;
    cr.get<std::string>(interface_address, "servername");
    if (interface_address.empty())
        interface_address = "127.0.0.1";
#ifdef INTERFACE_USING_LOCAL_SOCKET
    local_interface_endpoint_.path(interface_address);
#else
    parse_address(interface_address, local_interface_endpoint_, INTERFACE_PORT);
#endif

    // REMOTESERVERNAME
    interface_address.erase();
    cr.get<std::string>(interface_address, "remoteservername");
    if (interface_address.empty()) {
        using_remote_interface_ = false;
    }
    else {
        parse_address(interface_address, remote_interface_endpoint_, INTERFACE_PORT);
        using_remote_interface_ = true;
    }

    // DCAGENT
    std::string utip_address;
    cr.get<std::string>(utip_address, "dcagent");
    if (utip_address.empty() || utip_address == "none") {
        using_utip_ = false;
    }
    else {
        using_utip_ = true;
        utip_endpoint_.path(utip_address);
    }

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
        LOG_WARN("The license page was not defined, using the block page");
        license_page_ = block_page_;
    }

    // ERRORPAGE
    cr.get<std::string>(error_page_, "errorpage");
    if (error_page_.empty()) {
        LOG_WARN("The error page was not defined, using the block page");
        error_page_ = block_page_;
    }

    // SKIPPEDPREFIXES
    std::string prefixes;
    cr.get<std::string>(prefixes, "skippedprefixes");
    tokenizer::tokenize(prefixes, skipped_prefixes_);
}

void config_manager::parse_address(std::string &address,
        boost::asio::ip::tcp::endpoint &endpoint,
        unsigned short default_port)
{
    std::string::size_type colon = address.find(':');
    if (colon == std::string::npos || colon == address.size() - 1) {
        endpoint.address(boost::asio::ip::address_v4::from_string(address));
        endpoint.port(default_port);
    }
    else {
        endpoint.address(boost::asio::ip::address_v4::from_string(
                    address.substr(0, colon)));
        endpoint.port(boost::lexical_cast<unsigned short>(
                    address.substr(colon + 1)));
    }
}
