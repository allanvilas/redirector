#ifndef CONFIG_MANAGER_HPP
#define CONFIG_MANAGER_HPP

#include <boost/asio.hpp>
#include <boost/noncopyable.hpp>
#include <list>
#include <string>

class config_manager : private boost::noncopyable
{
    public:
        void load(const std::string &filename);

        const boost::asio::ip::tcp::endpoint &get_interface_endpoint() const;
        const boost::asio::ip::tcp::endpoint &get_utip_endpoint() const;

        const std::string &get_block_page() const;
        const std::string &get_license_page() const;
        const std::string &get_error_page() const;

        inline bool is_using_utip() const;
        inline bool is_using_subnet_lockdown() const;
        inline bool is_using_custom_block_pages() const;

        const std::list<std::string> &get_skipped_prefixes() const;

    private:
        bool using_utip_, using_subnet_lockdown_, using_custom_block_pages_;
        boost::asio::ip::tcp::endpoint interface_endpoint_, utip_endpoint_;
        std::string block_page_, license_page_, error_page_;
        std::list<std::string> skipped_prefixes_;

        void parse_address(std::string &address,
                boost::asio::ip::tcp::endpoint &endpoint,
                unsigned short default_port);
};

extern config_manager g_config_manager;

inline const boost::asio::ip::tcp::endpoint
&config_manager::get_interface_endpoint() const
{
    return interface_endpoint_;
}

inline const boost::asio::ip::tcp::endpoint
&config_manager::get_utip_endpoint() const
{
    return utip_endpoint_;
}

inline bool config_manager::is_using_utip() const
{
    return using_utip_;
}

inline bool config_manager::is_using_subnet_lockdown() const
{
    return using_subnet_lockdown_;
}

inline bool config_manager::is_using_custom_block_pages() const
{
    return using_custom_block_pages_;
}

inline const std::string &config_manager::get_block_page() const
{
    return block_page_;
}

inline const std::string &config_manager::get_license_page() const
{
    return license_page_;
}

inline const std::string &config_manager::get_error_page() const
{
    return error_page_;
}

inline const std::list<std::string>
&config_manager::get_skipped_prefixes() const
{
    return skipped_prefixes_;
}

#endif
