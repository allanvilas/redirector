#ifndef USER_CONTENT_RULE_CONDITION_HPP
#define USER_CONTENT_RULE_CONDITION_HPP

#include <string>

#include "content_rule_condition.hpp"
#include "processed_access.hpp"

class user_content_rule_condition : public content_rule_condition
{
    public:
        void configure(const std::string &user) { user_ = user; }
        bool matches(processed_access &pa) const { return pa.get_src_user() == user_; }

    private:
        std::string user_;
};

#endif
