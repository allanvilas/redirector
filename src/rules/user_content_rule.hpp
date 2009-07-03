#ifndef USER_CONTENT_RULE_HPP
#define USER_CONTENT_RULE_HPP

#include <list>
#include <string>

#include "content_rule.hpp"
#include "processed_access.hpp"

class user_content_rule : public content_rule
{
    public:
        explicit user_content_rule(std::list<std::string> &args);

        void load(std::list<std::string> &args);
        bool matches(const processed_access &pa) const;

    private:
        std::string user_;
};

inline user_content_rule::user_content_rule(std::list<std::string> &args)
{
    load(args);
}

inline void user_content_rule::load(std::list<std::string> &args)
{
    require_args(args, 1);
    user_ = args.front();
    args.pop_front();
    load_base(args);
}

inline bool user_content_rule::matches(const processed_access &pa) const
{
    return pa.get_src_user() == user_;
}

#endif
