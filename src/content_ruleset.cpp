#include <boost/algorithm/string.hpp>
#include <boost/foreach.hpp>
#include <boost/lexical_cast.hpp>
#include <boost/optional.hpp>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <list>
#include <string>
#include <stdexcept>

#include "rules/default_content_rule.hpp"
#include "rules/group_content_rule.hpp"
#include "rules/ip_content_rule.hpp"
#include "rules/range_content_rule.hpp"
#include "rules/subnet_content_rule.hpp"
#include "rules/user_content_rule.hpp"
#include "access_logger.hpp"
#include "config_manager.hpp"
#include "content_rule.hpp"
#include "content_ruleset.hpp"
#include "interface_client.hpp"
#include "query_result.hpp"
#include "tokenizer.hpp"
#include "utip_client.hpp"

content_ruleset::content_ruleset()
{
    if (g_config_manager.is_using_utip())
        utip_.reset(new utip_client(g_config_manager.get_utip_endpoint()));
}

void content_ruleset::load(const std::string &filename)
{
    // Open the rules file
    std::ifstream f(filename.c_str());
    if (!f.is_open())
        throw std::runtime_error("Failed to open for reading \
(make sure it's accessible)");

    // Parse the rules file and create the appropriate rule objects
    int line_number = 0;
    std::string line;
    while (std::getline(f, line)) {
        ++line_number;

        std::list<std::string> args;
        tokenizer::tokenize(line, args);
        if (args.empty() || args.front()[0] == '#')
            continue;

        std::string type(args.front());
        args.pop_front();

        try {
            create_rule(type, args);
        }
        catch (std::exception &e) {
            std::string err("Error parsing rules file at line ");
            err += boost::lexical_cast<std::string>(line_number) + ": ";
            err += e.what();
            throw std::runtime_error(err);
        }
    }
}

void content_ruleset::create_rule(const std::string &type,
        std::list<std::string> &args)
{
    if (type == "DEFAULT")
        default_list_.push_back(default_content_rule(args));
    else if (type == "IP")
        ip_list_.push_back(ip_content_rule(args));
    else if (type == "NET")
        subnet_list_.push_back(subnet_content_rule(args));
    else if (type == "RANGE")
        range_list_.push_back(range_content_rule(args));
    else if (type == "USER")
        user_list_.push_back(user_content_rule(args));
    else if (type == "GROUP")
        group_list_.push_back(group_content_rule(args));
    else
        throw std::runtime_error("Unknown content rule type");
}

inline void content_ruleset::send_allowed()
{
    putchar('\n');
    fflush(stdout);
}

void content_ruleset::send_page(const processed_access &pa,
        const std::string &page)
{
    BOOST_FOREACH(const std::string &prefix, g_config_manager.get_skipped_prefixes()) {
        if (boost::algorithm::starts_with(pa.get_url(), prefix)) {
            send_allowed();
            return;
        }
    }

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
    page += "?url=" + pa.get_url();
    page += "&reason=" + boost::lexical_cast<std::string>(qr.result());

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
#define CHECK_RULES(type) \
    do { \
        BOOST_FOREACH(const type##_content_rule &rule, type##_list_) { \
            if (rule.is_active() && rule.matches(pa)) \
                return &rule; \
        } \
    } while (false)

    CHECK_RULES(user);
    CHECK_RULES(group);
    CHECK_RULES(ip);
    CHECK_RULES(range);
    CHECK_RULES(subnet);
    CHECK_RULES(default);

    return NULL;
}

void content_ruleset::evaluate(processed_access &pa)
{
    // If there's no source user, try to resolve it with utip
    if (utip_.get() && pa.get_src_user().empty())
        utip_->resolve(pa);

    // If there's an user now, try to resolve it to a group and also check for IP lockdown
    if (!pa.get_src_user().empty()) {
        groups_.resolve(pa);
        if (g_config_manager.is_using_subnet_lockdown() && subnet_lockdown_.is_blocked(pa)) {
            query_result qr(query_result::BLOCKED_SUBNET_LOCKDOWN);
            g_access_logger.log(pa, qr);
            send_block_page(pa, qr);
            return;
        }
    }

    // Fetch the reference time and find the matching rule
    content_rule::fetch_reference_time();
    const content_rule *rule = find_rule(pa);
    if (!rule) {
        g_access_logger.log(pa, query_result(query_result::ALLOWED_NO_RULE));
        send_allowed();
        return;
    }

    // Get the interface response
    query_result qr;
    interface_.check(pa.get_url(), *rule, qr);

    // Parse it and send our response
    switch (qr.result()) {
        case query_result::ALLOWED_NO_MATCH:
        case query_result::ALLOWED_WHITELIST:
        case query_result::ALLOWED_CUSTOM_LIST:
        case query_result::ALLOWED_ALL_ALLOWED:
            g_access_logger.log(pa, qr);
            send_allowed();
            break;

        case query_result::BLOCKED_MATCH:
        case query_result::BLOCKED_BLACKLIST:
        case query_result::BLOCKED_CUSTOM_LIST:
        case query_result::BLOCKED_ALL_BLOCKED:
        case query_result::BLOCKED_EXTENSION:
            g_access_logger.log(pa, qr);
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
