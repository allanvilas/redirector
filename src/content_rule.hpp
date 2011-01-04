#ifndef CONTENT_RULE_HPP
#define CONTENT_RULE_HPP

#include <boost/array.hpp>
#include <list>
#include <stdint.h>
#include <string>

#include "config.hpp"
#include "interface_categories.hpp"
#include "processed_access.hpp"

class content_rule
{
    public:
        typedef boost::array<uint8_t, INTERFACE_MAX_CUSTOM_LISTS> custom_bitset_t;

        static void fetch_reference_time();

        virtual ~content_rule() {}

        bool is_active() const
        {
            return !time_spec_enabled_
                || (time_table_[reference_day_][reference_time_ / 8] & 1 << (reference_time_ % 8));
        }

        const interface_categories &get_base_cats() const
        {
            return base_cats_;
        }

        const custom_bitset_t &get_allowed_custom() const
        {
            return allowed_custom_;
        }

        const custom_bitset_t &get_blocked_custom() const
        {
            return blocked_custom_;
        }

        const custom_bitset_t &get_mixed_custom() const
        {
            return mixed_custom_;
        }

        virtual void load(std::list<std::string> &args) = 0;
        virtual bool matches(processed_access &pa) const = 0;

    protected:
        void require_args(const std::list<std::string> &args, size_t num);

        void load_base(std::list<std::string> &args);

    private:
        static int reference_day_, reference_time_;

        interface_categories base_cats_;
        custom_bitset_t allowed_custom_, blocked_custom_, mixed_custom_;

        bool time_spec_enabled_;
        uint8_t time_table_[7][180];

        void parse_base_specs(const std::string &val);
        void parse_custom_specs(const std::string &val);
        void parse_time_specs(const std::string &val);

        int hexdec(const std::string &val);
};

#endif
