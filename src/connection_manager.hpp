#ifndef CONNECTION_MANAGER_HPP
#define CONNECTION_MANAGER_HPP

#include <boost/asio.hpp>
#include <boost/noncopyable.hpp>

#include "utip_client.hpp"

class connection_manager : private boost::noncopyable
{
    public:
        connection_manager(boost::asio::ip::tcp::endpoint &interface_endpoint,
                boost::asio::ip::tcp::endpoint &utip_endpoint);

        void wait();

        void reset_tasks();
        void complete_task();

        utip_client &get_utip();

    private:
        static const int NUM_TASKS = 2;

        boost::asio::io_service io_service_;
        utip_client utip_;
        int num_tasks_;
};

inline connection_manager::connection_manager(
        boost::asio::ip::tcp::endpoint &interface_endpoint,
        boost::asio::ip::tcp::endpoint &utip_endpoint)
    : utip_(this, io_service_, utip_endpoint),
      num_tasks_(0)
{
}

inline void connection_manager::wait()
{
    io_service_.run();
}

inline void connection_manager::reset_tasks()
{
    num_tasks_ = 0;
}

inline void connection_manager::complete_task()
{
    if (++num_tasks_ == NUM_TASKS)
        io_service_.stop();
}

inline utip_client &connection_manager::get_utip()
{
    return utip_;
}

#endif
