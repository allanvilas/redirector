#include <boost/foreach.hpp>
#include <boost/lexical_cast.hpp>
#include <ctime>
#include <cstring>
#include <iostream>
#include <list>
#include <sstream>
#include <stdexcept>
#include <string>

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

void content_rule::parse_base_specs(const std::string &val)
{
    base_cats_.load(val);
}

void content_rule::parse_custom_specs(const std::string &val)
{
    allowed_custom_.assign(0);
    blocked_custom_.assign(0);
    mixed_custom_.assign(0);

    if (val.empty() || val == "X")
        return;

    std::string last_number;
    BOOST_FOREACH(char c, val) {
        if (c == 'P' || c == 'D') {
            size_t idx = boost::lexical_cast<size_t>(last_number);
            last_number.erase();

            if (idx >= INTERFACE_MAX_CUSTOM_LISTS) {
                LOG_WARN("Ignoring custom list specification above the limit (%u%c)", idx, c);
                continue;
            }

            size_t byte = idx / 8;
            int bit = idx % 8;
            if (c == 'P')
                allowed_custom_[byte] |= bit;
            else
                blocked_custom_[byte] |= bit;
            mixed_custom_[byte] |= bit;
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

    time_spec_enabled_ = true;
    for (int i = 0; i < 7; ++i)
        memset(&time_table_[i][0], 0, 180);

    std::string line;
    std::istringstream oss(val);
    while (std::getline(oss, line, ',')) {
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
            throw std::runtime_error("Invalid time rule");

        for (unsigned int i = start; i < end; ++i)
            time_table_[day][i / 8] |= 1 << (i % 8);
    }
}

void content_rule::require_args(const std::list<std::string> &args, size_t num)
{
    if (args.size() < num + 3)
        throw std::runtime_error("Missing arguments for content rule");
}

void content_rule::load_base(std::list<std::string> &args)
{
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
