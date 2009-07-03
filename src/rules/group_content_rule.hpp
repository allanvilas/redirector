#ifndef GROUP_CONTENT_RULE_HPP
#define GROUP_CONTENT_RULE_HPP

#include <list>
#include <string>

#include "content_rule.hpp"
#include "processed_access.hpp"

class group_content_rule : public content_rule
{
    public:
        explicit group_content_rule(std::list<std::string> &args);

        void load(std::list<std::string> &args);
        bool matches(const processed_access &pa) const;

    private:
        std::string group_;
};

inline group_content_rule::group_content_rule(std::list<std::string> &args)
{
    load(args);
}

inline void group_content_rule::load(std::list<std::string> &args)
{
    require_args(args, 1);
    group_ = args.front();
    args.pop_front();
    load_base(args);
}

inline bool group_content_rule::matches(const processed_access &pa) const
{
    return pa.get_src_group() == group_;
}

#endif
