#ifndef CONFIG_MANAGER_HPP
#define CONFIG_MANAGER_HPP

#include <boost/noncopyable.hpp>
#include <list>
#include <stdint.h>
#include <string>

#include "config.hpp"

class config_manager : private boost::noncopyable
{
    public:
        typedef enum {
            AccessLoggerTypeFile,
            AccessLoggerTypeSyslog
        } access_logger_type_t;

        void load(const std::string &filename);

        const std::string &get_local_iface_addr() const { return local_iface_addr_; }
        const std::string &get_remote_iface_addr() const { return remote_iface_addr_; }
        const std::string &get_utip_addr() const { return utip_addr_; }
#ifndef INTERFACE_USING_LOCAL_SOCKET
        uint16_t get_local_iface_port() const { return local_iface_port_; }
#endif
        uint16_t get_remote_iface_port() const { return remote_iface_port_; }
    
        int get_instance_id () const { return instance_id_; }

        const std::string &get_block_page() const { return block_page_; }
        const std::string &get_license_page() const { return license_page_; }
        const std::string &get_error_page() const { return error_page_; }
        const std::string &get_extra_info_block_page() const { return extra_info_block_page_; }
#ifdef LOCAL_WHITE_BLACKLISTS
    const std::string &get_local_list_dir() const { return local_list_dir_;}
#endif

        bool is_using_utip() const { return using_utip_; }
        bool is_using_subnet_lockdown() const { return using_subnet_lockdown_; }
        bool is_using_custom_block_pages() const { return using_custom_block_pages_; }
        bool is_using_traffic_quotas() const { return using_traffic_quotas_; }
        bool is_using_time_quotas() const { return using_time_quotas_; }
        bool is_using_remote_iface() const { return using_remote_iface_; }
        bool is_using_extra_info_block_page() const { return using_extra_info_block_page_; };

        const std::list<std::string> &get_skipped_prefixes() const { return skipped_prefixes_; }
        const std::list<std::string> &get_skipped_domains() const { return skipped_domains_; }

        access_logger_type_t get_access_logger_type() const { return access_logger_type_; }
        const std::string &get_file_access_logger_path() const { return file_access_logger_path_; }
        int get_syslog_access_logger_facility() const { return syslog_access_logger_facility_; }
        int get_syslog_access_logger_priority() const { return syslog_access_logger_priority_; }

        size_t get_user_limit_count() const {return user_limit_count_; }
        time_t get_user_limit_timeout() const {return user_limit_timeout_; }

    private:
        void parse_address(std::string &address, uint16_t &port_out, uint16_t default_port);

        bool using_remote_iface_, using_utip_;
        bool using_subnet_lockdown_, using_custom_block_pages_;
        bool using_traffic_quotas_, using_time_quotas_;
        bool using_extra_info_block_page_;

        std::string local_iface_addr_, remote_iface_addr_, utip_addr_;
        std::string extra_info_block_page_;
    
        int instance_id_;
    
#ifndef INTERFACE_USING_LOCAL_SOCKET
        uint16_t local_iface_port_;
#endif
        uint16_t remote_iface_port_;

        std::string block_page_, license_page_, error_page_;
    
#ifdef LOCAL_WHITE_BLACKLISTS
        std::string local_list_dir_;
#endif
        std::list<std::string> skipped_prefixes_;
        std::list<std::string> skipped_domains_;


        access_logger_type_t access_logger_type_;
        std::string file_access_logger_path_;
        int syslog_access_logger_facility_, syslog_access_logger_priority_;

        size_t user_limit_count_;
        time_t user_limit_timeout_;
};

extern config_manager g_config_manager;

#endif

