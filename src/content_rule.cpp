#include <boost/foreach.hpp>
#include <boost/lexical_cast.hpp>
#include <ctime>
#include <iostream>
#include <list>
#include <sstream>
#include <stdexcept>
#include <string>

#include "content_rule.hpp"

int content_rule::reference_day_, content_rule::reference_time_;

void content_rule::fetch_reference_time()
{
    time_t now(time(NULL));
    tm *local_now(localtime(&now));
    reference_day_ = local_now->tm_wday;
    reference_time_ = local_now->tm_hour;
}

void content_rule::parse_base_specs(const std::string &val)
{
    if (val.size() != 80)
        throw std::runtime_error("Wrong size for the base list bitset");

    base_bitset_.reserve(80);
    for (int i = 0; i < 16; ++i) {
        int nibble = 0;
        for (int j = 0; j < 4; ++j) {
            if (val[i * 4 + j] == '1')
                nibble |= 1 << (3 - j);
        }
        base_bitset_ += boost::lexical_cast<char>(nibble);
    }
}

void content_rule::parse_custom_specs(const std::string &val)
{
    for (int i = 0; i < NUM_CUSTOM_LISTS; ++i)
        allowed_custom_[i] = blocked_custom_[i] = false;
    if (val.empty() || val == "X")
        return;

    std::string last_number;
    BOOST_FOREACH(char c, val) {
        if (c == 'P' || c == 'D') {
            int idx = boost::lexical_cast<int>(last_number);
            last_number.erase();
            if (idx < 0 || idx > NUM_CUSTOM_LISTS)
                throw std::runtime_error("Custom list index out of range");
            if (c == 'P')
                allowed_custom_[idx] = true;
            else
                blocked_custom_[idx] = true;
        }
        else {
            last_number += c;
        }
    }
}

void content_rule::parse_time_specs(const std::string &val)
{
    if (val == "X") {
        time_spec_enabled_ = false;
        return;
    }

    if (val.size() != 42)
        throw std::runtime_error("Invalid time rule");

    time_spec_enabled_ = true;
    for (int i = 0; i < 7; ++i) {
        for (int j = 0; j < 3; ++j) {
            int byte = hexdec(val.substr(i * 6 + j * 2, 2));
            for (int k = 0; k < 7; ++k)
                time_table_[i][j * 8 + k] = byte & (1 << k);
        }
    }
}

void content_rule::require_args(const std::list<std::string> &args, size_t num)
{
    if (args.size() < num)
        throw std::runtime_error("Missing arguments for content rule");
}

void content_rule::load_base(std::list<std::string> &args)
{
    require_args(args, 3);

    // Base list specs
    parse_base_specs(args.front());
    args.pop_front();

    // Time specs
    parse_time_specs(args.front());
    args.pop_front();

    // Bandwidth specs (ignored, for now)
    args.pop_front();

    // Custom list specs
    if (args.empty())
        parse_custom_specs("");
    else
        parse_custom_specs(args.front());
}

int content_rule::hexdec(const std::string &val)
{
    int ret;
    std::istringstream iss(val);
    iss >> std::hex >> ret;
    if (iss.fail() && !iss.eof())
        throw std::runtime_error("Bad format for hexadecimal number");

    return ret;
}
