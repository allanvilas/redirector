#ifndef CONFIG_MANAGER_HPP
#define CONFIG_MANAGER_HPP

#include <boost/asio.hpp>
#include <boost/noncopyable.hpp>
#include <string>

class config_manager : private boost::noncopyable
{
    public:
        void load(const std::string &filename);

        const boost::asio::ip::tcp::endpoint &get_interface_endpoint() const;
        const boost::asio::ip::tcp::endpoint &get_utip_endpoint() const;

        inline bool is_using_utip() const;

    private:
        bool using_utip_;
        boost::asio::ip::tcp::endpoint interface_endpoint_, utip_endpoint_;
        std::string block_page_;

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

#endif
