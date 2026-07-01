#ifndef STREAM_CLIENT_HPP
#define STREAM_CLIENT_HPP

#include <boost/date_time/posix_time/posix_time_types.hpp>
#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>
#include <boost/bind.hpp>
#include <boost/optional.hpp>
#include <boost/array.hpp>
#include <cassert>

template<typename protocol_type, size_t buffer_size, int timeout_secs>
class stream_connector_base
{
    public:
        stream_connector_base()
            : m_socket(m_io_service),
              m_timer(m_io_service),
              m_connected(false),
              m_last_connect_succeeded(false)
        {
        }


        virtual ~stream_connector_base()
        {
            if (is_connected())
                disconnect();
        }

        void connect(boost::system::error_code &ec)
        {
            assert(!is_connected());

            boost::optional<boost::system::error_code> opt_ec;
            m_socket.async_connect(endpoint(), boost::bind(&stream_connector_base::set_ec, this,
                        boost::ref(opt_ec), boost::asio::placeholders::error));

            run_io(opt_ec);
            ec = *opt_ec;
            if (ec) {
                close_socket(false);
                m_last_connect_succeeded = false;
            }
            else {
                m_connected = true;
                m_last_connect_succeeded = true;
            }
        }

        void disconnect()
        {
            assert(m_connected);

            close_socket(true);
            m_connected = false;
        }

        void reconnect_if_needed(boost::system::error_code &ec)
        {
            if (!is_connected())
                connect(ec);
        }

        bool is_connected() const
        {
            return m_connected;
        }

        bool last_connect_succeeded() const
        {
            return m_last_connect_succeeded;
        }

        template<typename my_struct>
        void read_into(my_struct &s, boost::system::error_code &ec)
        {
            assert(m_connected);

            boost::optional<boost::system::error_code> opt_ec = boost::none;
            boost::asio::async_read(m_socket, boost::asio::buffer(&s, sizeof(s)),
                    boost::bind(&stream_connector_base::set_ec, this, boost::ref(opt_ec),
                        boost::asio::placeholders::error));

            run_io(opt_ec);
            ec = *opt_ec;
        }

        void read_all(size_t bytes, boost::system::error_code &ec)
        {
            assert(m_connected);

            boost::optional<boost::system::error_code> opt_ec = boost::none;
            boost::asio::async_read(m_socket, boost::asio::buffer(&m_buffer[0], bytes),
                    boost::bind(&stream_connector_base::set_ec, this, boost::ref(opt_ec),
                        boost::asio::placeholders::error));

            run_io(opt_ec);
            ec = *opt_ec;
        }

        void write_all(size_t bytes, boost::system::error_code &ec)
        {
            assert(m_connected);

            boost::optional<boost::system::error_code> opt_ec = boost::none;
            boost::asio::async_write(m_socket, boost::asio::buffer(&m_buffer[0], bytes),
                    boost::bind(&stream_connector_base::set_ec, this, boost::ref(opt_ec),
                        boost::asio::placeholders::error));

            run_io(opt_ec);
            ec = *opt_ec;
        }

    private:
        boost::asio::io_service m_io_service; // must be initialized before m_socket

    protected:
        boost::array<uint8_t, buffer_size> m_buffer;

        typename protocol_type::socket m_socket;

    private:
        boost::asio::deadline_timer m_timer;
        boost::optional<boost::system::error_code> m_timer_ec;

        bool m_connected, m_last_connect_succeeded;

        void set_ec(boost::optional<boost::system::error_code> &out, const boost::system::error_code &in)
        {
            out = in;
        }

        void run_io(boost::optional<boost::system::error_code> &ec)
        {
            m_timer_ec = boost::none;
            m_timer.expires_from_now(boost::posix_time::seconds(timeout_secs));
            m_timer.async_wait(boost::bind(&stream_connector_base::set_ec, this,
                        boost::ref(m_timer_ec), boost::asio::placeholders::error));

            m_io_service.reset();
            while (m_io_service.run_one()) {
                if (ec)
                    m_timer.cancel();
                else if (m_timer_ec)
                    m_socket.cancel();
            }
        }

        virtual void close_socket(bool gracefully = true)
        {
            if (m_socket.is_open())
                m_socket.close();
        }

        virtual const typename protocol_type::endpoint &endpoint() const = 0;
};

template<typename protocol_type, size_t buffer_size, int timeout_secs>
class stream_connector : public stream_connector_base<protocol_type, buffer_size, timeout_secs>
{
};

template<size_t buffer_size, int timeout_secs>
class stream_connector<boost::asio::ip::tcp, buffer_size, timeout_secs>
    : public stream_connector_base<boost::asio::ip::tcp, buffer_size, timeout_secs>
{
private:
    void close_socket(bool gracefully)
    {
        boost::asio::ip::tcp::socket &s = stream_connector_base<
            boost::asio::ip::tcp, buffer_size, timeout_secs>::m_socket;
        if (s.is_open()) {
            if (gracefully) {
                try { s.shutdown(boost::asio::ip::tcp::socket::shutdown_both); }
                catch (...) {}
            }
            s.close();
        }
    }
};

#endif
