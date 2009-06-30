#ifndef MESSAGE_CLIENT_HELPER_HPP
#define MESSAGE_CLIENT_HELPER_HPP

#include <algorithm>
#include <queue>

template<class T>
class message_client_helper : public T
{
    public:
        message_client_helper(boost::asio::io_service &io_service);

    private:
        virtual void read_callback(const boost::system::error_code &error,
                size_t bytes_transferred);

        virtual void message_callback(const boost::system::error_code &error,
                const char *message, size_t message_len) = 0;
};

template<class T>
inline message_client_helper<T>::message_client_helper(
        boost::asio::io_service &io_service)
    : T(io_service)
{
}

template<class T>
inline void message_client_helper<T>::read_callback(
        const boost::system::error_code &error,
        size_t bytes_transferred)
{
    if (error) {
        message_callback(error, NULL, 0);
        return;
    }

    // Parse the read buffer splitting it into messages and invoking the
    // callback on these messages
    size_t i, message_start = 0;
    for (i = T::read_bytes_; i != T::read_bytes_ + bytes_transferred; ++i) {
        if (T::buffer_[i] == '\n' || T::buffer_[i] == '\r') {
            if (message_start == i) {
                message_start = i + 1;
            }
            else {
                message_callback(boost::system::error_code(),
                        &T::buffer_[message_start], i - message_start);
                if (!T::socket().is_open()) return;
                message_start = i + 1;
            }
        }
    }

    // If the message start differs from the last parsed index, that means the
    // message isn't complete, so we try to read some more if we still have
    // buffer space available
    if (message_start != i + 1) {
        if (message_start == 0) {
            T::read_bytes_ = bytes_transferred;
        }
        else {
            std::copy(T::buffer_.begin() + message_start,
                    T::buffer_.begin() + i, T::buffer_.begin());
            T::read_bytes_ = i - message_start;
        }
        if (T::read_bytes_ == T::buffer_.size())
            message_callback(boost::asio::error::no_buffer_space, NULL, 0);
        else
            T::read();
    }
}

#endif
