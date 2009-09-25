#ifndef CONTENT_RULE_HPP
#define CONTENT_RULE_HPP

#include <list>
#include <bitset>
#include <string>

#include "interface_categories.hpp"
#include "processed_access.hpp"

class content_rule
{
    public:
        static const int NUM_CUSTOM_LISTS = 256;

        typedef std::bitset<NUM_CUSTOM_LISTS> custom_bitset_t;

        virtual ~content_rule() {}

        virtual void load(std::list<std::string> &args) = 0;
        virtual bool matches(const processed_access &pa) const = 0;

        static void fetch_reference_time();
        bool is_active() const;

        const interface_categories &get_base_cats() const;

        const custom_bitset_t &get_allowed_custom() const;
        const custom_bitset_t &get_blocked_custom() const;

    protected:
        void require_args(const std::list<std::string> &args, size_t num);

        void load_base(std::list<std::string> &args);

    private:
        interface_categories base_cats_;

        static int reference_day_, reference_time_;
        bool time_spec_enabled_;
        uint8_t time_table_[7][180];

        custom_bitset_t allowed_custom_, blocked_custom_;

        void parse_base_specs(const std::string &val);
        void parse_custom_specs(const std::string &val);
        void parse_time_specs(const std::string &val);

        int hexdec(const std::string &val);
};

inline bool content_rule::is_active() const
{
    return !time_spec_enabled_
        || (time_table_[reference_day_][reference_time_ / 8] & 1 << (reference_time_ % 8));
}

inline const interface_categories &content_rule::get_base_cats() const
{
    return base_cats_;
}

inline const content_rule::custom_bitset_t
&content_rule::get_allowed_custom() const
{
    return allowed_custom_;
}

inline const content_rule::custom_bitset_t
&content_rule::get_blocked_custom() const
{
    return blocked_custom_;
}

#endif
