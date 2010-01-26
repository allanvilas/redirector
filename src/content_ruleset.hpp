#ifndef CONTENT_RULESET_HPP
#define CONTENT_RULESET_HPP

#include <boost/noncopyable.hpp>
#include <list>
#include <memory>
#include <string>

#include "rules/default_content_rule.hpp"
#include "rules/group_content_rule.hpp"
#include "rules/ip_content_rule.hpp"
#include "rules/range_content_rule.hpp"
#include "rules/subnet_content_rule.hpp"
#include "rules/user_content_rule.hpp"
#include "block_page_manager.hpp"
#include "content_rule.hpp"
#include "groups_manager.hpp"
#include "interface_client.hpp"
#include "processed_access.hpp"
#include "query_result.hpp"
#include "subnet_lockdown_manager.hpp"
#include "utip_client.hpp"

class content_ruleset : private boost::noncopyable
{
    public:
        content_ruleset();

        void load(const std::string &filename);
        void load_groups(const std::string &filename);
        void load_subnet_lockdown(const std::string &filename);
        void load_custom_block_pages(const std::string &filename);

        void evaluate(processed_access &pa);

    private:
        interface_client interface_;
        std::auto_ptr<utip_client> utip_;
        groups_manager groups_;
        subnet_lockdown_manager subnet_lockdown_;
        block_page_manager block_pages_;

        std::list<default_content_rule> default_list_;
        std::list<group_content_rule> group_list_;
        std::list<ip_content_rule> ip_list_;
        std::list<range_content_rule> range_list_;
        std::list<subnet_content_rule> subnet_list_;
        std::list<user_content_rule> user_list_;

        void create_rule(const std::string &type, std::list<std::string> &args);
        const content_rule *find_rule(processed_access &pa);

        void send_allowed();
        void send_page(const processed_access &pa, const std::string &page);

        void send_block_page(const processed_access &pa, const query_result &qr);
        void send_license_page(const processed_access &pa);
        void send_error_page(const processed_access &pa);
};

inline void content_ruleset::load_groups(const std::string &filename)
{
    groups_.load(filename);
}

inline void content_ruleset::load_subnet_lockdown(const std::string &filename)
{
    subnet_lockdown_.load(filename);
}

inline void content_ruleset::load_custom_block_pages(const std::string &filename)
{
    block_pages_.load(filename);
}

#endif
