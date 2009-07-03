#ifndef CONTENT_RULE_HPP
#define CONTENT_RULE_HPP

#include <list>
#include <string>

#include "interface_categories.hpp"
#include "processed_access.hpp"

class interface_client;

class content_rule
{
    public:
        virtual ~content_rule() {}

        virtual void load(std::list<std::string> &args) = 0;
        virtual bool matches(const processed_access &pa) const = 0;

        static void fetch_reference_time();
        bool is_active() const;

    protected:
        void require_args(const std::list<std::string> &args, size_t num);

        void load_base(std::list<std::string> &args);

    private:
        static const int NUM_CUSTOM_LISTS = 256;

        interface_categories base_cats_;

        static int reference_day_, reference_time_;
        bool time_spec_enabled_;
        bool time_table_[7][24];

        bool allowed_custom_[NUM_CUSTOM_LISTS];
        bool blocked_custom_[NUM_CUSTOM_LISTS];

        void parse_base_specs(const std::string &val);
        void parse_custom_specs(const std::string &val);
        void parse_time_specs(const std::string &val);

        int hexdec(const std::string &val);

    friend class interface_client;
};

inline bool content_rule::is_active() const
{
    return !time_spec_enabled_ || time_table_[reference_day_][reference_time_];
}

#endif
