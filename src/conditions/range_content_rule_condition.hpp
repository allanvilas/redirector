#ifndef RANGE_CONTENT_RULE_CONDITION_HPP
#define RANGE_CONTENT_RULE_CONDITION_HPP

#include <boost/asio.hpp>
#include <stdexcept>
#include <string>

#include "content_rule_condition.hpp"
#include "processed_access.hpp"

class range_content_rule_condition : public content_rule_condition
{
    public:
        void configure(const std::string &range)
        {
            std::string::size_type pos = range.find('-');
            if (pos == std::string::npos || pos == 0 || pos == range.size() - 1)
                throw std::runtime_error("Invalid range specification");

            start_address_ = boost::asio::ip::address_v4::from_string(range.substr(0, pos));
            end_address_ = boost::asio::ip::address_v4::from_string(range.substr(pos + 1));
            if (start_address_ > end_address_)
                throw std::runtime_error("Range start is greater than the end");
        }

        bool matches(processed_access &pa) const
        {
            return pa.get_src_address() >= start_address_ && pa.get_src_address() <= end_address_;
        }

    private:
        boost::asio::ip::address_v4 start_address_, end_address_;
};

#endif
