#ifndef TCP_CLIENT_HPP
#define TCP_CLIENT_HPP

#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>

#include "config.hpp"
#include "client.hpp"

template<size_t buffer_len = DEFAULT_RECV_BUFFER_LEN,
         int timeout_secs = DEFAULT_TIMEOUT_SECS>
class tcp_client
    : public client<boost::asio::ip::tcp::socket, buffer_len, timeout_secs>
{
    public:
        explicit tcp_client(boost::asio::io_service &io_service);

    protected:
        void connect(const boost::asio::ip::tcp::endpoint &endpoint);
        void close();

    private:
        void call_connect_callback(const boost::system::error_code &error);

        virtual void connect_callback(
                const boost::system::error_code &error) = 0;
};

template<size_t buffer_len, int timeout_secs>
inline tcp_client<buffer_len, timeout_secs>::tcp_client(
        boost::asio::io_service &io_service)
    : client<boost::asio::ip::tcp::socket, buffer_len, timeout_secs>(
            io_service)
{
}

template<size_t buffer_len, int timeout_secs>
inline void tcp_client<buffer_len, timeout_secs>::close()
{
    client<boost::asio::ip::tcp::socket, buffer_len,
        timeout_secs>::socket().shutdown(
                boost::asio::ip::tcp::socket::shutdown_both);
    client<boost::asio::ip::tcp::socket, buffer_len, timeout_secs>::close();
}

template<size_t buffer_len, int timeout_secs>
inline void tcp_client<buffer_len, timeout_secs>::connect(
        const boost::asio::ip::tcp::endpoint &endpoint)
{
    client<boost::asio::ip::tcp::socket, buffer_len,
        timeout_secs>::socket().async_connect(endpoint,
                boost::bind(&tcp_client::call_connect_callback,
                    this, boost::asio::placeholders::error));
}

template<size_t buffer_len, int timeout_secs>
inline void tcp_client<buffer_len, timeout_secs>::call_connect_callback(
        const boost::system::error_code &error)
{
    client<boost::asio::ip::tcp::socket, buffer_len,
        timeout_secs>::timer_.cancel();
    connect_callback(error);
}

#endif
