#ifndef DEFAULT_CONTENT_RULE_HPP
#define DEFAULT_CONTENT_RULE_HPP

#include <list>
#include <string>

#include "content_rule.hpp"
#include "processed_access.hpp"

class default_content_rule : public content_rule
{
    public:
        explicit default_content_rule(std::list<std::string> &args);

        void load(std::list<std::string> &args);
        bool matches(const processed_access &pa) const;
};

inline default_content_rule::default_content_rule(std::list<std::string> &args)
{
    load(args);
}

inline void default_content_rule::load(std::list<std::string> &args)
{
    require_args(args, 1);
    args.pop_front();
    load_base(args);
}

inline bool default_content_rule::matches(const processed_access &pa) const
{
    return true;
}

#endif
