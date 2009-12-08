#ifndef SUBNET_CONTENT_RULE_HPP
#define SUBNET_CONTENT_RULE_HPP

#include <list>
#include <string>

#include "content_rule.hpp"
#include "processed_access.hpp"
#include "subnet.hpp"

class subnet_content_rule : public content_rule
{
    public:
        explicit subnet_content_rule(std::list<std::string> &args);

        void load(std::list<std::string> &args);
        bool matches(processed_access &pa) const;

    private:
        subnet m_subnet;
};

inline subnet_content_rule::subnet_content_rule(std::list<std::string> &args)
{
    load(args);
}

inline void subnet_content_rule::load(std::list<std::string> &args)
{
    require_args(args, 1);

    m_subnet.load(args.front());

    args.pop_front();
    load_base(args);
}

inline bool subnet_content_rule::matches(processed_access &pa) const
{
    return m_subnet.matches(pa.get_src_address().to_ulong());
}

#endif
