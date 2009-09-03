#include <boost/date_time/posix_time/posix_time_types.hpp>
#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>
#include <boost/bind.hpp>
#include <boost/optional.hpp>
#include <cassert>
#include <string>

#include "tcp_client.hpp"

tcp_client::tcp_client(int buffer_size, int timeout_secs)
    : streambuf_(buffer_size),
      connected_(false),
      socket_(io_service_),
      timer_(io_service_),
      timeout_secs_(timeout_secs)
{
}

void tcp_client::set_error_code(tcp_client::optional_ec_t &opt_ec,
        const boost::system::error_code &ec)
{
    opt_ec = ec;
}

void tcp_client::run_io(tcp_client::optional_ec_t &ec)
{
    timer_ec_ = boost::none;
    timer_.expires_from_now(boost::posix_time::seconds(timeout_secs_));
    timer_.async_wait(boost::bind(&tcp_client::set_error_code,
                this, timer_ec_, boost::asio::placeholders::error));

    io_service_.reset();
    while (io_service_.run_one()) {
        if (ec)
            timer_.cancel();
        else if (timer_ec_)
            socket_.cancel();
    }

    if (!ec)
        ec = timer_ec_;
}

void tcp_client::connect(tcp_client::optional_ec_t &ec,
        const boost::asio::ip::tcp::endpoint &endpoint)
{
    assert(!connected_);

    ec = boost::none;
    socket_.async_connect(endpoint, boost::bind(&tcp_client::set_error_code,
                this, boost::ref(ec), boost::asio::placeholders::error));
    run_io(ec);
    if (ec && *ec) {
        if (socket_.is_open())
            socket_.close();
    }
    else {
        connected_ = true;
    }
}

void tcp_client::disconnect() throw()
{
    assert(connected_);

    if (socket_.is_open()) {
        try { socket_.shutdown(boost::asio::ip::tcp::socket::shutdown_both); }
        catch (...) {}
        socket_.close();
    }
    connected_ = false;
}

void tcp_client::read(tcp_client::optional_ec_t &ec, char delim)
{
    assert(connected_);

    ec = boost::none;
    boost::asio::async_read_until(socket_, streambuf_, delim,
            boost::bind(&tcp_client::set_error_code, this,
                boost::ref(ec), boost::asio::placeholders::error));
    run_io(ec);
}

void tcp_client::write(tcp_client::optional_ec_t &ec,
        const boost::asio::const_buffers_1 &buffer)
{
    assert(connected_);

    ec = boost::none;
    boost::asio::async_write(socket_, buffer,
            boost::bind(&tcp_client::set_error_code,
                this, boost::ref(ec), boost::asio::placeholders::error));
    run_io(ec);
}
