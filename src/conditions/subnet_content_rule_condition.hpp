#ifndef SUBNET_CONTENT_RULE_CONDITION_HPP
#define SUBNET_CONTENT_RULE_CONDITION_HPP

#include <string>

#include "content_rule_condition.hpp"
#include "processed_access.hpp"
#include "subnet.hpp"

class subnet_content_rule_condition : public content_rule_condition
{
    public:
        void configure(const std::string &subnet) { m_subnet.load(subnet); }
        bool matches(processed_access &pa) const { return m_subnet.matches(pa.get_src_address().to_ulong()); }

    private:
        subnet m_subnet;
};

#endif
