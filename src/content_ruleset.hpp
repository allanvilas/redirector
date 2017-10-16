#ifndef CONTENT_RULESET_HPP
#define CONTENT_RULESET_HPP

#include <boost/noncopyable.hpp>
#include <confuse.h>
#include <list>
#include <memory>
#include <string>

#include "block_page_manager.hpp"
#include "content_rule.hpp"
#include "groups_manager.hpp"
#include "interface_client.hpp"
#include "processed_access.hpp"
#include "query_result.hpp"
#include "quota_manager.hpp"
#include "subnet_lockdown_manager.hpp"
#include "utip_client.hpp"
#include "arpDatabase.hpp"
#ifdef LOCAL_WHITE_BLACKLISTS
#include "local_white_blacklists.hpp"
#endif

class content_ruleset : private boost::noncopyable
{
    public:
        content_ruleset();
        ~content_ruleset();

        void load(const std::string &filename);
        void load_groups(const std::string &filename) { groups_.load(filename); }
        void load_subnet_lockdown(const std::string &filename) { subnet_lockdown_.load(filename); }
        void load_custom_block_pages(const std::string &filename) { block_pages_.load(filename); }
        void load_traffic_quotas(const std::string &filename) { traffic_quota_.load(filename); }
        void load_time_quotas(const std::string &filename) { time_quota_.load(filename); }

        void evaluate(processed_access &pa);

    private:
        interface_client interface_;
#ifdef LOCAL_WHITE_BLACKLISTS
        local_white_blacklists locallists_;
#endif
        std::auto_ptr<utip_client> utip_;
#ifdef ARPDATABASE
	arpDatabase arp_;
#endif
        groups_manager groups_;
        subnet_lockdown_manager subnet_lockdown_;
        block_page_manager block_pages_;
        quota_manager traffic_quota_;
        quota_manager time_quota_;

        std::list<content_rule *> rules_;

        const content_rule *find_rule(processed_access &pa);

        void run_quota_exceeded_command(const std::string &cmd, const processed_access &pa);

        void send_allowed();
        void send_page(const processed_access &pa, const std::string &page);

        void send_block_page(const processed_access &pa, const query_result &qr);
        void send_license_page(const processed_access &pa);
        void send_error_page(const processed_access &pa);
        bool match_domain_name(const std::string url, const std::string domain);
};

#endif
