#ifndef GROUP_CONTENT_RULE_CONDITION_HPP
#define GROUP_CONTENT_RULE_CONDITION_HPP

#include <string>

#include "content_rule_condition.hpp"
#include "processed_access.hpp"

class group_content_rule_condition : public content_rule_condition
{
    public:
        void configure(const std::string &group) { group_ = group; }

        bool matches(processed_access &pa) const
        {
            if (pa.get_src_groups().count(group_)) {
                pa.set_matched_group(group_);
                return true;
            }
            else {
                return false;
            }
        }

    private:
        std::string group_;
};

#endif
