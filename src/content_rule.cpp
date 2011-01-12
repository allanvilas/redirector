#include <boost/lexical_cast.hpp>
#include <ctime>
#include <cstring>
#include <list>
#include <sstream>
#include <stdexcept>

#include "conditions/ip_content_rule_condition.hpp"
#include "conditions/group_content_rule_condition.hpp"
#include "conditions/range_content_rule_condition.hpp"
#include "conditions/subnet_content_rule_condition.hpp"
#include "conditions/user_content_rule_condition.hpp"
#include "config.hpp"
#include "content_rule.hpp"
#include "logger.hpp"

int content_rule::reference_day_, content_rule::reference_time_;

void content_rule::fetch_reference_time()
{
    time_t now(time(NULL));
    tm *local_now(localtime(&now));
    reference_day_ = local_now->tm_wday;
    reference_time_ = local_now->tm_hour * 60 + local_now->tm_min;
}

void content_rule::parse_conditions(cfg_t *rule)
{
#define CREATE_CONDITION(key, cls) \
    do { \
        if (cfg_size(match, key)) { \
            cls *cond = new cls; \
            cond_list->push_back(cond); \
            cond->configure(cfg_getstr(match, key)); \
        } \
    } while(false);

    for (size_t i = 0; i < cfg_size(rule, "match"); ++i) {
        boost::ptr_list<content_rule_condition> *cond_list = new boost::ptr_list<content_rule_condition>;
        conditions_.push_back(cond_list);
        cfg_t *match = cfg_getnsec(rule, "match", i);
        CREATE_CONDITION("ip", ip_content_rule_condition);
        CREATE_CONDITION("subnet", subnet_content_rule_condition);
        CREATE_CONDITION("range", range_content_rule_condition);
        CREATE_CONDITION("user", user_content_rule_condition);
        CREATE_CONDITION("group", group_content_rule_condition);
    }

#undef IF_CREATE_CONDITION
}

void content_rule::parse_time_specs(cfg_t *rule)
{
    size_t num_specs = cfg_size(rule, "activation_periods");
    if (num_specs == 0) {
        time_spec_enabled_ = false;
        return;
    }

    time_spec_enabled_ = true;
    for (int i = 0; i < 7; ++i)
        memset(&time_table_[i][0], 0, 180);

    for (size_t i = 0; i < num_specs; ++i) {
        std::string line(cfg_getnstr(rule, "activation_periods", i));

        std::string s_day, s_start, s_end;
        std::istringstream oss2(line);
        if (!std::getline(oss2, s_day, '-'))
            throw std::runtime_error("Invalid time rule");
        if (!std::getline(oss2, s_start, '-'))
            throw std::runtime_error("Invalid time rule");
        if (!std::getline(oss2, s_end, '-'))
            throw std::runtime_error("Invalid time rule");

        unsigned int day = boost::lexical_cast<unsigned int>(s_day);
        unsigned int start = boost::lexical_cast<unsigned int>(s_start);
        unsigned int end = boost::lexical_cast<unsigned int>(s_end);

        start = (start / 100) * 60 + start % 100;
        end = (end / 100) * 60 + end % 100;

        if (day > 6 || start > 1439 || end > 1440 || start > end)
            throw std::runtime_error("Invalid activation period");

        for (unsigned int i = start; i < end; ++i)
            time_table_[day][i / 8] |= 1 << (i % 8);
    }
}

void content_rule::parse_custom(cfg_t *rule, const char *key, custom_bitset_t &bitset)
{
    for (size_t i = 0; i < cfg_size(rule, key); ++i) {
        int idx = cfg_getnint(rule, key, i);
        if (idx >= INTERFACE_MAX_CUSTOM_LISTS) {
            LOG_WARN("Ignoring custom list index above the limit (%d)", idx);
            continue;
        }
        else if (idx < 0) {
            throw std::runtime_error("Bad custom list index");
        }
        size_t byte = idx / 8;
        int bit = 1 << (idx % 8);
        bitset[byte] |= bit;
        mixed_custom_[byte] |= bit;
    }
}

void content_rule::parse_custom_specs(cfg_t *rule)
{
    assert(INTERFACE_MAX_CUSTOM_LISTS % 8 == 0);

    allowed_custom_.assign(0);
    blocked_custom_.assign(0);
    mixed_custom_.assign(0);

    parse_custom(rule, "allowed_custom", allowed_custom_);
    parse_custom(rule, "blocked_custom", blocked_custom_);
}

void content_rule::configure(cfg_t *rule)
{
    parse_conditions(rule);
    parse_time_specs(rule);
    parse_custom_specs(rule);
    base_cats_.configure(rule);

    if (cfg_size(rule, "traffic_quota")) {
        std::string quota_str(cfg_getstr(rule, "traffic_quota"));
        if (quota_str.empty())
            throw std::runtime_error("Invalid traffic quota specification");
        uint64_t multiplier = 1;
        char unit = quota_str[quota_str.size() - 1];
        if (unit == 'K')
            multiplier = 1024LL;
        else if (unit == 'M')
            multiplier = 1024LL * 1024LL;
        else if (unit == 'G')
            multiplier = 1024LL * 1024LL * 1024LL;
        if (multiplier != 1LL) {
            quota_str = quota_str.substr(0, quota_str.size() - 1);
            if (quota_str.empty())
                throw std::runtime_error("Invalid traffic quota specification");
        }
        traffic_quota_ = boost::lexical_cast<uint64_t>(quota_str) * multiplier;
    }
    else {
        traffic_quota_ = boost::none;
    }

    if (cfg_size(rule, "time_quota")) {
        std::string quota_str(cfg_getstr(rule, "time_quota"));
        if (quota_str.empty())
            throw std::runtime_error("Invalid time quota specification");
        uint64_t multiplier = 1;
        char unit = quota_str[quota_str.size() - 1];
        if (unit == 'm')
            multiplier = 60LL;
        else if (unit == 'h')
            multiplier = 60LL * 60LL;
        if (multiplier != 1LL) {
            quota_str = quota_str.substr(0, quota_str.size() - 1);
            if (quota_str.empty())
                throw std::runtime_error("Invalid time quota specification");
        }
        time_quota_ = boost::lexical_cast<uint64_t>(quota_str) * multiplier;
    }
    else {
        time_quota_ = boost::none;
    }

    if (cfg_size(rule, "quota_exceeded_command"))
        quota_exceeded_command_ = cfg_getstr(rule, "quota_exceeded_command");
    else
        quota_exceeded_command_.erase();
}

bool content_rule::matches(processed_access &pa) const
{
    if (conditions_.empty())
        return true;

    boost::ptr_list<boost::ptr_list<content_rule_condition> >::const_iterator it;
    for (it = conditions_.begin(); it != conditions_.end(); ++it) {
        bool does_match = true;
        boost::ptr_list<content_rule_condition>::const_iterator it2;
        for (it2 = it->begin(); it2 != it->end(); ++it2) {
            if (!it2->matches(pa)) {
                does_match = false;
                break;
            }
        }
        if (does_match)
            return true;
    }
    return false;
}
