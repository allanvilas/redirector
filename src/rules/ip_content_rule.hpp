#ifndef IP_CONTENT_RULE_HPP
#define IP_CONTENT_RULE_HPP

#include <boost/asio.hpp>
#include <list>
#include <string>

#include "content_rule.hpp"
#include "processed_access.hpp"

class ip_content_rule : public content_rule
{
    public:
        explicit ip_content_rule(std::list<std::string> &args);

        void load(std::list<std::string> &args);
        bool matches(const processed_access &pa) const;

    private:
        boost::asio::ip::address_v4 address_;
};

inline ip_content_rule::ip_content_rule(std::list<std::string> &args)
{
    load(args);
}

inline void ip_content_rule::load(std::list<std::string> &args)
{
    require_args(args, 1);
    address_ = boost::asio::ip::address_v4::from_string(args.front());
    args.pop_front();
    load_base(args);
}

inline bool ip_content_rule::matches(const processed_access &pa) const
{
    return pa.get_src_address() == address_;
}

#endif
