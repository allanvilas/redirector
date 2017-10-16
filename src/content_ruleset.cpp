#include <boost/algorithm/string.hpp>
#include <boost/foreach.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/optional.hpp>
#include <sys/wait.h>
#include <cstdio>
#include <iostream>
#include <list>
#include <regex>
#include <string>
#include <stdexcept>
#include <unistd.h>

#include "access_logger.hpp"
#include "config_manager.hpp"
#include "confuse_wrappers.hpp"
#include "content_rule.hpp"
#include "content_ruleset.hpp"
#include "interface_client.hpp"
#include "query_result.hpp"
#include "utip_client.hpp"
#include "arpDatabase.hpp"
#include "user_limit.hpp"

extern bool matchGlobPattern(const char *target, const char *pattern);

content_ruleset::content_ruleset()
{
#ifndef ARPDATABASE
    if (g_config_manager.is_using_utip())
        utip_.reset(new utip_client);
#endif

#ifdef LOCAL_WHITE_BLACKLISTS
    locallists_.load();
#endif
}

content_ruleset::~content_ruleset()
{
    BOOST_FOREACH(content_rule *rule, rules_)
        delete rule;
}

void content_ruleset::load(const std::string &filename)
{
    static cfg_opt_t match_opts[] = {
        CPP_CFG_STR("ip", NULL, CFGF_NODEFAULT),
        CPP_CFG_STR("subnet", NULL, CFGF_NODEFAULT),
        CPP_CFG_STR("range", NULL, CFGF_NODEFAULT),
        CPP_CFG_STR("user", NULL, CFGF_NODEFAULT),
        CPP_CFG_STR("group", NULL, CFGF_NODEFAULT),
        CFG_END()
    };

    cfg_opt_t rule_opts[] = {
        CPP_CFG_SEC("match", match_opts, CFGF_MULTI),
        CPP_CFG_STR_LIST("activation_periods", "{}", CFGF_NONE),
        CPP_CFG_BOOL("all_allowed", cfg_false, CFGF_NONE),
        CPP_CFG_BOOL("all_blocked", cfg_false, CFGF_NONE),
        CPP_CFG_INT_LIST("blocked_categories", "{}", CFGF_NONE),
        CPP_CFG_INT_LIST("allowed_custom", "{}", CFGF_NONE),
        CPP_CFG_INT_LIST("blocked_custom", "{}", CFGF_NONE),
        CPP_CFG_BOOL("apply_whitelist", cfg_false, CFGF_NONE),
        CPP_CFG_BOOL("apply_blacklist", cfg_false, CFGF_NONE),
        CPP_CFG_STR("traffic_quota", 0, CFGF_NODEFAULT),
        CPP_CFG_STR("time_quota", 0, CFGF_NODEFAULT),
        CPP_CFG_STR("quota_exceeded_command", 0, CFGF_NODEFAULT),
        CFG_END()
    };

    cfg_opt_t opts[] = {
        CPP_CFG_SEC("rule", rule_opts, CFGF_MULTI),
        CFG_END()
    };

    cfg_t *cfg = cfg_init(opts, CFGF_NONE);
    switch (cfg_parse(cfg, filename.c_str())) {
        case CFG_FILE_ERROR:
            cfg_free(cfg);
            throw std::runtime_error("Failed to open rules file for reading (make sure it's accessible)");
        case CFG_SUCCESS:
            break;
        case CFG_PARSE_ERROR:
        default:
            cfg_free(cfg);
            throw std::runtime_error("Error parsing the configuration file");
            break;
    }

    try {
        for (size_t i = 0; i < cfg_size(cfg, "rule"); ++i) {
            content_rule *rule = new content_rule;
            rules_.push_back(rule);
            rule->configure(cfg_getnsec(cfg, "rule", i));
        }
    }
    catch (...) {
        cfg_free(cfg);
        throw;
    }

    cfg_free(cfg);
}

void content_ruleset::run_quota_exceeded_command(const std::string &cmd, const processed_access &pa)
{
    std::string newcmd(boost::replace_all_copy(cmd, "%ADDRESS%", pa.get_src_address().to_string()));
    if (fork() == 0) {
        if (fork() == 0) {
            static const char *shell = NULL;
            if (!shell) {
                shell = getenv("SHELL");
                if (!shell)
                    shell = "/bin/sh";
            }
            execl(shell, shell, "-c", newcmd.c_str(), NULL);
        }
        exit(0);
    }
    wait(NULL);
}

inline void content_ruleset::send_allowed()
{
    putchar('\n');
    fflush(stdout);
}

void content_ruleset::send_page(const processed_access &pa, const std::string &page)
{
    std::cout << "302:" << page << std::endl;
}

inline void content_ruleset::send_block_page(const processed_access &pa, const query_result &qr)
{
    // Define the base page
    std::string page;
    if (g_config_manager.is_using_custom_block_pages() && !pa.get_src_user().empty()) {
        boost::optional<const std::string &> custom_page = block_pages_.get_page(pa);
        if (custom_page)
            page = *custom_page;
    }
    else {
        page = g_config_manager.get_block_page();
    }

    // Add the arguments
    page += "?blocked_url=" + pa.get_url();
    page += "&reason=" + boost::lexical_cast<std::string>(qr.result());
    page += "&user=" + pa.get_src_user();
    page += "&ip=" + pa.get_src_address().to_string();
    page += "&instance_id=" + boost::lexical_cast<std::string>(g_config_manager.get_instance_id());

    // Add the matched indices
    page += "&match=";
    bool first = true;
    BOOST_FOREACH(size_t idx, qr.matched_indices()) {
        if (first)
            first = false;
        else
            page += ',';
        page += boost::lexical_cast<std::string>(idx);
    }
    if (g_config_manager.is_using_extra_info_block_page())
        page += g_config_manager.get_extra_info_block_page();    

    // Send it away
    send_page(pa, page);
}

inline void content_ruleset::send_license_page(const processed_access &pa)
{
    send_page(pa, g_config_manager.get_license_page());
}

inline void content_ruleset::send_error_page(const processed_access &pa)
{
    send_page(pa, g_config_manager.get_error_page());
}

const content_rule *content_ruleset::find_rule(processed_access &pa)
{
    BOOST_FOREACH(const content_rule *rule, rules_) {
        if (rule->is_active() && rule->matches(pa))
            return rule;
    }
    return NULL;
}

bool content_ruleset::match_domain_name(const std::string url, const std::string domain)
{
    std::string wildcard_domain = "*" + domain + "/*";
    return matchGlobPattern(url.c_str(), domain.c_str());
}

void content_ruleset::evaluate(processed_access &pa)
{
    // Check user limit with ip address
    std::string ip = pa.get_src_address().to_string();

#ifdef ENABLE_USER_LIMIT
    if (!g_user_limit.insert(ip)){
        query_result qr(query_result::BLOCKED_USER_LIMIT_COUNT);
        send_block_page(pa, qr);
        return;
    }
#endif

    // Check the skipped prefixes
    BOOST_FOREACH(const std::string &prefix, g_config_manager.get_skipped_prefixes()) {
        if (match_domain_name(pa.get_url(), prefix)) {
            send_allowed();
            return;
        }
    }

    // Check the skipped domains
    BOOST_FOREACH(const std::string &domain, g_config_manager.get_skipped_domains()) {
         if (boost::algorithm::ends_with(pa.get_url(), domain)) {
             send_allowed();
             return;
         }
    }
#ifndef ARPDATABASE
    // If there's no source user, try to resolve it with utip
    if (utip_.get() && pa.get_src_user().empty())
        utip_->resolve(pa);
#endif

#ifdef ARPDATABASE
	pa.set_src_user (arp_.getArpFromIp(pa.get_src_address().to_string()));
#endif

    // If there's an user now, try to resolve it to a group and also check for IP lockdown
    if (!pa.get_src_user().empty()) {
        groups_.resolve(pa);
        if (g_config_manager.is_using_subnet_lockdown() && subnet_lockdown_.is_blocked(pa)) {
            query_result qr(query_result::BLOCKED_SUBNET_LOCKDOWN);
            g_access_logger->log(pa, qr);
            send_block_page(pa, qr);
            return;
        }
    }

    // Fetch the reference time and find the matching rule
    content_rule::fetch_reference_time();
    const content_rule *rule = find_rule(pa);
    if (!rule) {
        g_access_logger->log(pa, query_result(query_result::ALLOWED_NO_RULE));
        send_allowed();
        return;
    }

    // Check the traffic quotas
    if (g_config_manager.is_using_traffic_quotas()) {
        boost::optional<uint64_t> quota(rule->get_traffic_quota());
        if (quota && traffic_quota_.is_over_quota(pa, *quota)) {
            if (!rule->quota_exceeded_command().empty())
                run_quota_exceeded_command(rule->quota_exceeded_command(), pa);
            query_result qr(query_result::BLOCKED_TRAFFIC_QUOTA);
            g_access_logger->log(pa, qr);
            send_block_page(pa, qr);
            return;
        }
    }

    // Check the time quotas
    if (g_config_manager.is_using_time_quotas()) {
        boost::optional<uint64_t> quota(rule->get_time_quota());
        if (quota && time_quota_.is_over_quota(pa, *quota)) {
            if (!rule->quota_exceeded_command().empty())
                run_quota_exceeded_command(rule->quota_exceeded_command(), pa);
            query_result qr(query_result::BLOCKED_TIME_QUOTA);
            g_access_logger->log(pa, qr);
            send_block_page(pa, qr);
            return;
        }
    }

    // Get the interface response
    query_result qr;
    try {
        interface_.check(pa.get_url(), *rule, qr);
    }
    catch (std::exception &e) {
        LOGGER_LOG_ERR("Interface check failed: %s", e.what());
        qr.configure(query_result::ERROR_COMMUNICATION);
    }

    // The user should be able to configure this to block access on communication error.
    // This was created for Netprotection.
    if (qr.result() == query_result::ERROR_COMMUNICATION) {
        qr.configure(query_result::ALLOWED_ON_ERROR_COMMUNICATION);
    }


#ifdef LOCAL_WHITE_BLACKLISTS
    locallists_.checklocal(pa.get_url(), *rule, qr);
#endif

    // Parse it and send our response
    switch (qr.result()) {
        case query_result::ALLOWED_NO_MATCH:
        case query_result::ALLOWED_WHITELIST:
        case query_result::ALLOWED_CUSTOM_LIST:
        case query_result::ALLOWED_ALL_ALLOWED:
        case query_result::ALLOWED_ON_ERROR_COMMUNICATION:
            g_access_logger->log(pa, qr);
            send_allowed();
            break;

        case query_result::BLOCKED_MATCH:
        case query_result::BLOCKED_BLACKLIST:
        case query_result::BLOCKED_CUSTOM_LIST:
        case query_result::BLOCKED_ALL_BLOCKED:
            g_access_logger->log(pa, qr);
            send_block_page(pa, qr);
            break;

        case query_result::ERROR_LICENSE:
            send_license_page(pa);
            break;

        case query_result::ERROR_COMMUNICATION:
        case query_result::ERROR_GENERAL:
            send_error_page(pa);
            break;

        default:
            assert(false);
            break;
    }
}

