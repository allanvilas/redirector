#ifndef SUBNET_CONTENT_RULE_HPP
#define SUBNET_CONTENT_RULE_HPP

#include <list>
#include <string>

#include "content_rule.hpp"
#include "processed_access.hpp"

class subnet_content_rule : public content_rule
{
    public:
        explicit subnet_content_rule(std::list<std::string> &args);

        void load(std::list<std::string> &args);
        bool matches(const processed_access &pa) const;

    private:
        unsigned long network_, mask_;
};

inline subnet_content_rule::subnet_content_rule(std::list<std::string> &args)
{
    load(args);
}

inline bool subnet_content_rule::matches(const processed_access &pa) const
{
    return (pa.get_src_address().to_ulong() & mask_) == network_;
}

#endif
