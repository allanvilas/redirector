#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>
#include <boost/foreach.hpp>
#include <algorithm>
#include <iostream>
#include <string>

#include "access_logger.hpp"
#include "config.hpp"
#include "config_manager.hpp"
#include "content_rule.hpp"
#include "extension_filter.hpp"
#include "interface_categories.hpp"
#include "interface_client.hpp"
#include "logger.hpp"

interface_client::interface_client(
        const boost::asio::ip::tcp::endpoint &endpoint)
    : tcp_client(INTERFACE_RECV_BUFFER_LEN, INTERFACE_TIMEOUT_SECS),
      buffer_(INTERFACE_SEND_BUFFER_LEN)
{
    optional_ec_t ec;
    connect(ec, endpoint);
    if (ec && *ec)
        LOG_WARN("Interface connection error: %s", ec->message().c_str());
}

inline bool interface_client::compare_custom(
        const content_rule::custom_bitset_t &list,
        const std::string &str)
{
    int i = 0;
    BOOST_FOREACH(char c, str) {
        if (c != '0') {
            c = c > '9' ? c - 'A' + 10 : c - '0';
            if (c & 1 << 0 && list[i * 4 + 3])
                return true;
            else if (c & 1 << 1 && list[i * 4 + 2])
                return true;
            else if (c & 1 << 2 && list[i * 4 + 1])
                return true;
            else if (c & 1 << 3 && list[i * 4])
                return true;
        }
        ++i;
    }

    return false;
}

interface_client::result_t interface_client::check(const std::string &url,
        const content_rule &rule, std::string &base_res)
{
    optional_ec_t ec;

    // Try to connect if we aren't connected already
    if (!is_connected()) {
        connect(ec, g_config_manager.get_interface_endpoint());
        if (ec && *ec) {
            LOG_WARN("Interface connection error: %s", ec->message().c_str());
            return COMMUNICATION_ERROR;
        }
    }

    // Prepare the write buffer
    const interface_categories::cat_array_t &cats
        = rule.get_base_cats().get_cats();
    if (buffer_.size() < url.size() + cats.size() + 1)
        buffer_.resize(url.size() + cats.size() + 1);
    std::copy(rule.get_base_cats().get_cats().begin(),
            rule.get_base_cats().get_cats().end(),
            buffer_.begin());
    std::copy(url.begin(), url.end(), buffer_.begin() + cats.size());
    buffer_[url.size() + cats.size()] = '\n';

    // Write the categories and the URL, followed by the terminator
    write(ec, boost::asio::buffer(&buffer_[0], url.size() + cats.size() + 1));
    if (ec && *ec) {
        LOG_WARN("Interface write error: %s", ec->message().c_str());
        disconnect();
        return COMMUNICATION_ERROR;
    }

    // Read until a vertical tab is found
    streambuf_.consume(streambuf_.size());
    read(ec, '\v');
    if (ec && *ec) {
        LOG_WARN("Interface read error: %s", ec->message().c_str());
        disconnect();
        return COMMUNICATION_ERROR;
    }

    // Create an istream based on the read data
    std::istream in(&streambuf_);

    // Check for the special case of a license problem
    if (streambuf_.size() == 5) {
        char res[4];
        in.read(res, 4);
        if (res[0] == 'E' && res[1] == 'X' && res[2] == 'P' && res[3] == 'L') {
            return LICENSE_ISSUE;
        }
        else {
            disconnect();
            return COMMUNICATION_ERROR;
        }
    }

    // Now we need exactly 86 bytes for the protocol
    else if (streambuf_.size() != 4 + 2
            + content_rule::NUM_CUSTOM_LISTS / 4
            + interface_categories::NUM_SELECTABLE_CATEGORIES / 4) {
        LOG_WARN("Interface protocol mismatch");
        disconnect();
        return COMMUNICATION_ERROR;
    }

    // Fetch the return value and the bitsets
    char r[4];
    std::string custom_res;
    in.read(r, 4);
    getline(in, base_res, '*');
    getline(in, custom_res, '\v');
    if (base_res.size() != interface_categories::NUM_SELECTABLE_CATEGORIES / 4
            || custom_res.size() != content_rule::NUM_CUSTOM_LISTS / 4) {
        LOG_WARN("Interface protocol mismatch");
        disconnect();
        return COMMUNICATION_ERROR;
    }

    // Calculate the initial veredict based on the interface response
    const interface_categories &bcats = rule.get_base_cats();
    interface_client::result_t veredict = bcats.intersects(base_res) ? BLOCKED : ALLOWED;

    // Check for extension block
    if (veredict == ALLOWED && ext_.load(url)) {
        if ((bcats.is_binary_ext_blocked() && ext_.is_binary())
                || (bcats.is_audio_ext_blocked() && ext_.is_audio())
                || (bcats.is_video_ext_blocked() && ext_.is_video()))
            veredict = BLOCKED;
    }

    // Check the block and allow all rules (they're mutually exclusive, their
    // representation in the bitset is misleading)
    if (veredict == BLOCKED && rule.get_base_cats().is_all_allowed())
        veredict = ALLOWED;
    else if (veredict == ALLOWED && rule.get_base_cats().is_all_blocked())
        veredict = BLOCKED;

    // Check the black and white lists
    if (veredict == ALLOWED && rule.get_base_cats().is_blacklist_set(base_res))
        veredict = BLOCKED;
    if (veredict == BLOCKED && rule.get_base_cats().is_whitelist_set(base_res))
        veredict = ALLOWED;

    // Check the blocked and allowed custom lists
    if (veredict == ALLOWED && compare_custom(rule.get_blocked_custom(), custom_res))
        veredict = BLOCKED;
    if (veredict == BLOCKED && compare_custom(rule.get_allowed_custom(), custom_res))
        veredict = ALLOWED;

    return veredict;
}
