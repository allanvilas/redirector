#ifndef SHARED_BUFFER_HPP
#define SHARED_BUFFER_HPP

#include <boost/shared_ptr.hpp>
#include <string>
#include <vector>

class shared_buffer
{
    public:
        typedef boost::asio::const_buffer value_type;
        typedef const boost::asio::const_buffer* const_iterator;

        explicit shared_buffer(const std::string &str)
            : data_(new std::vector<char>(str.begin(), str.end())),
              buffer_(boost::asio::buffer(*data_))
        {
        }

        const boost::asio::const_buffer* begin() const { return &buffer_; }
        const boost::asio::const_buffer* end() const { return &buffer_ + 1; }

    private:
        boost::shared_ptr<std::vector<char> > data_;
        boost::asio::const_buffer buffer_;
};

#endif
