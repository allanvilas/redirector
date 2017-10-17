#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include <sstream>
#include <stdexcept>
#include <syslog.h>
#include <iostream>

#include "config_manager.hpp"
#include "config_reader.hpp"
#include "logger.hpp"
#include "tokenizer.hpp"

config_manager g_config_manager;

void config_manager::load(const std::string &filename)
{
    config_reader cr;
    cr.load(filename);

    // ServerName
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

    // RemoteServerName
    cr.get<std::string>(remote_iface_addr_, "remoteservername");
    if (remote_iface_addr_.empty()) {
        using_remote_iface_ = false;
    }
    else {
        parse_address(remote_iface_addr_, remote_iface_port_, INTERFACE_PORT);
        using_remote_iface_ = true;
    }

    // DCAgent
    cr.get<std::string>(utip_addr_, "dcagent");
    using_utip_ = !utip_addr_.empty() && utip_addr_ != "none";

    // SubnetLockdown
    if (!cr.get<bool>(using_subnet_lockdown_, "subnetlockdown"))
        using_subnet_lockdown_ = false;

    // TrafficQuotas
    if (!cr.get<bool>(using_traffic_quotas_, "trafficquotas"))
        using_traffic_quotas_ = false;

    // TimeQuotas
    if (!cr.get<bool>(using_time_quotas_, "timequotas"))
        using_time_quotas_ = false;

    // BlockPage
    cr.get<std::string>(block_page_, "blockpage");
    if (block_page_.empty())
        throw std::runtime_error("The block page was not defined");

    cr.get<std::string>(extra_info_block_page_,"extrainfoblockpage");
    if (extra_info_block_page_.empty())
       using_extra_info_block_page_ = false;
    else
       using_extra_info_block_page_ = true;


    // CustomBlockPages
    if (!cr.get<bool>(using_custom_block_pages_, "customblockpages"))
        using_custom_block_pages_ = false;

    // LicensePage
    cr.get<std::string>(license_page_, "licensepage");
    if (license_page_.empty()) {
        LOGGER_LOG_WARN("The license page was not defined, using the block page");
        license_page_ = block_page_;
    }

    // ErrorPage
    cr.get<std::string>(error_page_, "errorpage");
    if (error_page_.empty()) {
        LOGGER_LOG_WARN("The error page was not defined, using the block page");
        error_page_ = block_page_;
    }
    
    // Instance ID
    if (!cr.get<int>(instance_id_,"instance_id")) {
        instance_id_ = 0;
    }

    // SkippedPrefixes
    std::string prefixes;
    cr.get<std::string>(prefixes, "skippedprefixes");
    tokenizer::tokenize(prefixes, skipped_prefixes_);

    // SkippedDomains
    std::string domains;
    cr.get<std::string>(domains, "skippeddomains");
    tokenizer::tokenize(domains, skipped_domains_);

    // AccessLogger
    std::string logger_str;
    cr.get<std::string>(logger_str, "accesslogger");
    boost::to_lower(logger_str);
    if (logger_str == "syslog") {
        access_logger_type_ = AccessLoggerTypeSyslog;
    }
    else {
        if (!logger_str.empty() && logger_str != "file") {
            LOGGER_LOG_WARN("Unknown access logger type `%s', assuming `file'", logger_str.c_str());
        }
        access_logger_type_ = AccessLoggerTypeFile;
    }

    // AccessLoggerPath
    cr.get<std::string>(file_access_logger_path_, "accessloggerpath");
    if (file_access_logger_path_.empty()) {
        file_access_logger_path_ = DEFAULT_LOG_FILE;
    }
    
    // Local Lists path
#ifdef LOCAL_WHITE_BLACKLISTS
    cr.get<std::string>(local_list_dir_,"locallistdir");
    if (local_list_dir_.empty()) {
        local_list_dir_ = DEFAULT_LOCAL_LIST_DIR;
    }
#endif

    std::map<std::string, int> facilities;
#define DECLARE_FACILITY(f) \
    do { \
        facilities[#f] = f; \
    } while (false)
    DECLARE_FACILITY(LOG_AUTH);
    DECLARE_FACILITY(LOG_AUTHPRIV);
    DECLARE_FACILITY(LOG_DAEMON);
    DECLARE_FACILITY(LOG_FTP);
    DECLARE_FACILITY(LOG_KERN);
    DECLARE_FACILITY(LOG_LPR);
    DECLARE_FACILITY(LOG_MAIL);
    DECLARE_FACILITY(LOG_NEWS);
    DECLARE_FACILITY(LOG_SYSLOG);
    DECLARE_FACILITY(LOG_USER);
    DECLARE_FACILITY(LOG_UUCP);
    DECLARE_FACILITY(LOG_LOCAL0);
    DECLARE_FACILITY(LOG_LOCAL1);
    DECLARE_FACILITY(LOG_LOCAL2);
    DECLARE_FACILITY(LOG_LOCAL3);
    DECLARE_FACILITY(LOG_LOCAL4);
    DECLARE_FACILITY(LOG_LOCAL5);
    DECLARE_FACILITY(LOG_LOCAL6);
    DECLARE_FACILITY(LOG_LOCAL7);
#undef DECLARE_FACILITY

    // AccessLoggerSyslogFacility
    std::string facilityStr;
    cr.get<std::string>(facilityStr, "accessloggersyslogfacility");
    if (facilityStr.empty()) {
        syslog_access_logger_facility_ = LOG_DAEMON;
    }
    else {
        boost::to_upper(facilityStr);
        std::map<std::string, int>::iterator it = facilities.find(facilityStr);
        if (it == facilities.end()) {
            LOGGER_LOG_WARN("Unknown syslog facility `%s', using LOG_DAEMON instead", facilityStr.c_str());
            syslog_access_logger_facility_ = LOG_DAEMON;

            std::ostringstream oss;
            for (it = facilities.begin(); it != facilities.end(); ++it) {
                if (it != facilities.begin())
                    oss << ", ";
                oss << it->first;
            }

            LOGGER_LOG_INFO("AccessLoggerSyslogFacility should be one of: %s", oss.str().c_str());
        }
        else {
            syslog_access_logger_facility_ = it->second;
        }
    }

    std::map<std::string, int> priorities;
#define DECLARE_PRIORITY(p) \
    do { \
        priorities[#p] = p; \
    } while (false)
    DECLARE_PRIORITY(LOG_EMERG);
    DECLARE_PRIORITY(LOG_ALERT);
    DECLARE_PRIORITY(LOG_CRIT);
    DECLARE_PRIORITY(LOG_ERR);
    DECLARE_PRIORITY(LOG_WARNING);
    DECLARE_PRIORITY(LOG_NOTICE);
    DECLARE_PRIORITY(LOG_INFO);
    DECLARE_PRIORITY(LOG_DEBUG);
#undef DECLARE_PRIORITY

    // AccessLoggerSyslogPriority
    std::string priorityStr;
    cr.get<std::string>(priorityStr, "accessloggersyslogpriority");
    if (priorityStr.empty()) {
        syslog_access_logger_priority_ = LOG_INFO;
    }
    else {
        boost::to_upper(priorityStr);
        std::map<std::string, int>::iterator it = priorities.find(priorityStr);
        if (it == priorities.end()) {
            LOGGER_LOG_WARN("Unknown syslog priority `%s', using LOG_INFO instead", priorityStr.c_str());
            syslog_access_logger_priority_ = LOG_INFO;

            std::ostringstream oss;
            for (it = priorities.begin(); it != priorities.end(); ++it) {
                if (it != priorities.begin())
                    oss << ", ";
                oss << it->first;
            }

            LOGGER_LOG_INFO("AccessLoggerSyslogPriority should be one of: %s", oss.str().c_str());
        }
        else {
            syslog_access_logger_priority_ = it->second;
        }
    }

    // UserLimit
    if (!cr.get<time_t>(user_limit_timeout_, "userlimittimeout")){
        user_limit_timeout_ = DEFAULT_USER_LIMIT_TIMEOUT_SECS;
    }

    if (!cr.get<size_t>(user_limit_count_, "userlimitcount")){
        user_limit_count_ = DEFAULT_USER_LIMIT_COUNT;
    }
}

void config_manager::parse_address(std::string &address, uint16_t &port_out, uint16_t default_port)
{
    std::string::size_type colon = address.find(':');
    if (colon == std::string::npos || colon == address.size() - 1) {
        port_out = default_port;
    }
    else {
        port_out = boost::lexical_cast<uint16_t>(address.substr(colon + 1));
        address = address.substr(0, colon);
    }
}

