#ifndef CONFIG_MANAGER_HPP
#define CONFIG_MANAGER_HPP

#include <boost/asio.hpp>
#include <boost/noncopyable.hpp>
#include <list>
#include <string>

#include "config.hpp"

class config_manager : private boost::noncopyable
{
    public:
#ifdef INTERFACE_USING_LOCAL_SOCKET
        typedef boost::asio::local::stream_protocol interface_protocol_type;
#else
        typedef boost::asio::ip::tcp interface_protocol_type;
#endif

#ifdef UTIP_USING_LOCAL_SOCKET
        typedef boost::asio::local::stream_protocol utip_protocol_type;
#else
        typedef boost::asio::ip::tcp utip_protocol_type;
#endif

        void load(const std::string &filename);

        const interface_protocol_type::endpoint &get_interface_endpoint() const
        {
            return interface_endpoint_;
        }

        const utip_protocol_type::endpoint &get_utip_endpoint() const
        {
            return utip_endpoint_;
        }

        const std::string &get_block_page() const
        {
            return block_page_;
        }

        const std::string &get_license_page() const
        {
            return license_page_;
        }

        const std::string &get_error_page() const
        {
            return error_page_;
        }

        inline bool is_using_utip() const
        {
            return using_utip_;
        }

        inline bool is_using_subnet_lockdown() const
        {
            return using_subnet_lockdown_;
        }

        inline bool is_using_custom_block_pages() const
        {
            return using_custom_block_pages_;
        }

        const std::list<std::string> &get_skipped_prefixes() const
        {
            return skipped_prefixes_;
        }

    private:
        interface_protocol_type::endpoint interface_endpoint_;
        utip_protocol_type::endpoint utip_endpoint_;

        bool using_utip_, using_subnet_lockdown_, using_custom_block_pages_;
        std::string block_page_, license_page_, error_page_;
        std::list<std::string> skipped_prefixes_;

        void parse_address(std::string &address,
                boost::asio::ip::tcp::endpoint &endpoint,
                unsigned short default_port);
};

extern config_manager g_config_manager;

#endif
