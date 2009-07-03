#ifndef RANGE_CONTENT_RULE_HPP
#define RANGE_CONTENT_RULE_HPP

#include <boost/asio.hpp>
#include <list>
#include <stdexcept>
#include <string>

#include "content_rule.hpp"
#include "processed_access.hpp"

class range_content_rule : public content_rule
{
    public:
        explicit range_content_rule(std::list<std::string> &args);

        void load(std::list<std::string> &args);
        bool matches(const processed_access &pa) const;

    private:
        boost::asio::ip::address_v4 start_address_, end_address_;
};

inline range_content_rule::range_content_rule(std::list<std::string> &args)
{
    load(args);
}

inline void range_content_rule::load(std::list<std::string> &args)
{
    require_args(args, 2);

    start_address_ = boost::asio::ip::address_v4::from_string(args.front());
    args.pop_front();
    end_address_ = boost::asio::ip::address_v4::from_string(args.front());
    args.pop_front();

    if (start_address_ > end_address_)
        throw std::runtime_error("Range start is greater than the end");

    load_base(args);
}

inline bool range_content_rule::matches(const processed_access &pa) const
{
    return pa.get_src_address() >= start_address_
        && pa.get_src_address() <= end_address_;
}

#endif
