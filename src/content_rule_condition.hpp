#ifndef CONTENT_RULE_CONDITION_HPP
#define CONTENT_RULE_CONDITION_HPP

#include "processed_access.hpp"

class content_rule_condition
{
    public:
        virtual ~content_rule_condition() {};
        virtual bool matches(processed_access &pa) const = 0;
};

#endif
