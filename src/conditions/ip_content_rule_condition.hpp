#ifndef IP_CONTENT_RULE_CONDITION_HPP
#define IP_CONTENT_RULE_CONDITION_HPP

#include <boost/asio.hpp>
#include <string>

#include "content_rule_condition.hpp"
#include "processed_access.hpp"

class ip_content_rule_condition : public content_rule_condition
{
    public:
        void configure(const std::string &address) { address_ = boost::asio::ip::address_v4::from_string(address); }
        bool matches(processed_access &pa) const { return pa.get_src_address() == address_; }

    private:
        boost::asio::ip::address_v4 address_;
};

#endif
