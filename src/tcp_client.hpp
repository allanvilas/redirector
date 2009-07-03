#ifndef TCP_CONNECTION_HPP
#define TCP_CONNECTION_HPP

#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>
#include <boost/noncopyable.hpp>
#include <boost/optional.hpp>
#include <string>
#include <vector>

class tcp_client : private boost::noncopyable
{
    public:
        tcp_client(int buffer_size, int timeout_secs);

    protected:
        typedef boost::optional<boost::system::error_code> optional_ec_t;

        boost::asio::streambuf streambuf_;

        bool is_connected() const;
        void connect(optional_ec_t &ec,
                const boost::asio::ip::tcp::endpoint &endpoint);
        void disconnect();

        void read(optional_ec_t &ec, char delim = '\n');

        void write(optional_ec_t &ec,
                const boost::asio::const_buffers_1 &buffer);
        void write(optional_ec_t &ec,
                const boost::asio::mutable_buffers_1 &buffer);
        void write(optional_ec_t &ec, const std::string &str);

    private:
        boost::asio::io_service io_service_;
        boost::asio::ip::tcp::socket socket_;

        boost::asio::deadline_timer timer_;
        optional_ec_t timer_ec_;
        int timeout_secs_;

        void set_error_code(optional_ec_t &opt_ec,
                const boost::system::error_code &ec);

        void run_io(optional_ec_t &ec);
};

inline bool tcp_client::is_connected() const
{
    return socket_.is_open();
}

inline void tcp_client::write(tcp_client::optional_ec_t &ec,
        const boost::asio::mutable_buffers_1 &buffer)
{
    write(ec, boost::asio::const_buffers_1(buffer));
}

inline void tcp_client::write(tcp_client::optional_ec_t &ec,
        const std::string &str)
{
    write(ec, boost::asio::buffer(str.c_str(), str.size()));
}

#endif
