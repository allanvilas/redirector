#ifndef CLIENT_HPP
#define CLIENT_HPP

#include <boost/system/error_code.hpp>
#include <boost/array.hpp>
#include <boost/asio.hpp>
#include <boost/bind.hpp>
#include <boost/noncopyable.hpp>

#include "config.hpp"
#include "logger.hpp"
#include "shared_buffer.hpp"

template<class T,
         size_t buffer_len = DEFAULT_RECV_BUFFER_LEN,
         int timeout_secs = DEFAULT_TIMEOUT_SECS>
class client : private boost::noncopyable
{
    protected:
        static const int NO_TIMEOUT = -1;

        boost::array<char, buffer_len> buffer_;
        size_t read_bytes_;

        boost::asio::deadline_timer timer_;

        explicit client(boost::asio::io_service &io_service);

        T &socket();

        void read(int timeout = timeout_secs);
        void write(const std::string &str);

        void set_timer(int timeout = timeout_secs);

        virtual void reset();
        virtual void close();

    private:
        T socket_;

        void call_read_callback(const boost::system::error_code &error,
                                size_t bytes_transferred);
        void call_write_callback(const boost::system::error_code &error);

        virtual void read_callback(
                const boost::system::error_code &error,
                size_t bytes_transferred) = 0;
        virtual void write_callback(
                const boost::system::error_code &error);
        virtual void timer_callback(
                const boost::system::error_code &error);
};

template<class T, size_t buffer_len, int timeout_secs>
inline client<T, buffer_len, timeout_secs>::client(
        boost::asio::io_service &io_service)
    : read_bytes_(0),
      timer_(io_service),
      socket_(io_service)
{
}

template<class T, size_t buffer_len, int timeout_secs>
inline T &client<T, buffer_len, timeout_secs>::socket()
{
    return socket_;
}

template<class T, size_t buffer_len, int timeout_secs>
inline void client<T, buffer_len, timeout_secs>::read(int timeout)
{
    socket_.async_read_some(boost::asio::buffer(&buffer_[read_bytes_],
            buffer_.size() - read_bytes_),
            boost::bind(&client::call_read_callback,
                this, boost::asio::placeholders::error,
                boost::asio::placeholders::bytes_transferred));

    set_timer(timeout);
}

template<class T, size_t buffer_len, int timeout_secs>
inline void client<T, buffer_len, timeout_secs>::write(
        const std::string &str)
{
    shared_buffer buffer(str);
    boost::asio::async_write(socket_, buffer,
            boost::bind(&client::call_write_callback,
                this, boost::asio::placeholders::error));

    set_timer();
}

template<class T, size_t buffer_len, int timeout_secs>
inline void client<T, buffer_len, timeout_secs>::set_timer(int timeout)
{
    if (timeout != NO_TIMEOUT) {
        timer_.expires_from_now(boost::posix_time::seconds(timeout_secs));
        timer_.async_wait(boost::bind(&client::timer_callback,
                    this, boost::asio::placeholders::error));
    }
}

template<class T, size_t buffer_len, int timeout_secs>
inline void client<T, buffer_len, timeout_secs>::reset()
{
    read_bytes_ = 0;
}

template<class T, size_t buffer_len, int timeout_secs>
inline void client<T, buffer_len, timeout_secs>::close()
{
    socket_.close();
}

template<class T, size_t buffer_len, int timeout_secs>
inline void client<T, buffer_len, timeout_secs>::call_read_callback(
        const boost::system::error_code &error,
        size_t bytes_transferred)
{
    timer_.cancel();
    read_callback(error, bytes_transferred);
}

template<class T, size_t buffer_len, int timeout_secs>
inline void client<T, buffer_len, timeout_secs>::call_write_callback(
        const boost::system::error_code &error)
{
    timer_.cancel();
    write_callback(error);
}

template<class T, size_t buffer_len, int timeout_secs>
inline void client<T, buffer_len, timeout_secs>::write_callback(
        const boost::system::error_code &error)
{
    if (error) {
        LOG_WARN("Write error: %s", error.message().c_str());
        close();
    }

    read();
}

template<class T, size_t buffer_len, int timeout_secs>
inline void client<T, buffer_len, timeout_secs>::timer_callback(
        const boost::system::error_code &error)
{
    if (error == boost::asio::error::operation_aborted)
        return;
    else if (error == boost::asio::error::timed_out)
        LOG_WARN("Connection timed out");
    else
        LOG_WARN("Timer error: %s", error.message().c_str());

    close();
}

#endif
