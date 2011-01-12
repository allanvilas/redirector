#ifndef CONTENT_RULE_HPP
#define CONTENT_RULE_HPP

#include <boost/ptr_container/ptr_list.hpp>
#include <boost/array.hpp>
#include <boost/noncopyable.hpp>
#include <boost/optional.hpp>
#include <confuse.h>
#include <stdint.h>
#include <string>

#include "config.hpp"
#include "content_rule_condition.hpp"
#include "interface_categories.hpp"
#include "processed_access.hpp"

class content_rule : private boost::noncopyable
{
    public:
        typedef boost::array<uint8_t, INTERFACE_MAX_CUSTOM_LISTS> custom_bitset_t;

        static void fetch_reference_time();

        bool is_active() const
        {
            return !time_spec_enabled_
                || (time_table_[reference_day_][reference_time_ / 8] & 1 << (reference_time_ % 8));
        }

        const interface_categories &get_base_cats() const { return base_cats_; }
        const custom_bitset_t &get_allowed_custom() const { return allowed_custom_; }
        const custom_bitset_t &get_blocked_custom() const { return blocked_custom_; }
        const custom_bitset_t &get_mixed_custom() const { return mixed_custom_; }
        boost::optional<uint64_t> get_traffic_quota() const { return traffic_quota_; }
        boost::optional<uint64_t> get_time_quota() const { return time_quota_; }
        const std::string &quota_exceeded_command() const { return quota_exceeded_command_; }

        void configure(cfg_t *rule);
        bool matches(processed_access &pa) const;

    private:
        static int reference_day_, reference_time_;

        boost::ptr_list<boost::ptr_list<content_rule_condition> > conditions_;

        interface_categories base_cats_;
        custom_bitset_t allowed_custom_, blocked_custom_, mixed_custom_;

        bool time_spec_enabled_;
        uint8_t time_table_[7][180];

        boost::optional<uint64_t> traffic_quota_, time_quota_;
        std::string quota_exceeded_command_;

        void parse_conditions(cfg_t *rule);
        void parse_time_specs(cfg_t *rule);
        void parse_custom(cfg_t *rule, const char *key, custom_bitset_t &bitset);
        void parse_custom_specs(cfg_t *rule);

        int hexdec(const std::string &val);
};

#endif
