#ifndef CONFIG_MANAGER_HPP
#define CONFIG_MANAGER_HPP

#include <boost/asio.hpp>
#include <boost/noncopyable.hpp>
#include <string>

class config_manager : private boost::noncopyable
{
    public:
        void load(const std::string &filename);

    private:
        bool using_utip_;
        boost::asio::ip::tcp::endpoint interface_endpoint_, utip_endpoint_;
        std::string block_page_;

        void parse_address(std::string &address,
                boost::asio::ip::tcp::endpoint &endpoint,
                unsigned short default_port);
};

extern config_manager g_config_manager;

#endif
