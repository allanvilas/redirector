#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>
#include <boost/foreach.hpp>
#include <algorithm>
#include <iostream>
#include <stdexcept>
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
            c -= '0';
            if (c & 1 << 0 && list[i * 4 + 3])
                return true;
            else if (c & 1 << 1 && list[i * 4 + 2])
                return true;
            else if (c & 1 << 2 && list[i * 4 + 1])
                return true;
            else if (list[i * 4])
                return true;
        }
        ++i;
    }

    return false;
}

inline interface_client::result_t interface_client::do_check(
        const std::string &url, const content_rule &rule,
        std::string &base_res)
{
    optional_ec_t ec;

    // Try to connect if we aren't connected already
    if (!is_connected()) {
        connect(ec, g_config_manager.get_interface_endpoint());
        if (ec && *ec) {
            LOG_WARN("Interface connection error: %s", ec->message().c_str());
            disconnect();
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

    // Check for extension block
    if (ext_.load(url)) {
        if ((rule.get_base_cats().is_binary_ext_blocked() && ext_.is_binary())
                || (rule.get_base_cats().is_audio_ext_blocked()
                    && ext_.is_audio())
                || (rule.get_base_cats().is_video_ext_blocked()
                    && ext_.is_video()))
            return BLOCKED;
    }

    // Calculate the veredict based on the allow all and block all rules and
    // also based on the interface response
    interface_client::result_t veredict;
    if (rule.get_base_cats().is_all_allowed()) {
        veredict = ALLOWED;
    }
    else if (rule.get_base_cats().is_all_blocked()) {
        veredict = BLOCKED;
    }
    else if (r[0] == 'B' && r[1] == 'L' && r[2] == 'O' && r[3] == 'Q') {
        if (rule.get_base_cats().intersects(base_res))
            veredict = BLOCKED;
        else
            veredict = ALLOWED;
    }
    else {
        veredict = ALLOWED;
    }

    // Check the custom lists and return
    if (veredict == BLOCKED) {
        if (compare_custom(rule.get_allowed_custom(), custom_res))
            return ALLOWED;
        return BLOCKED;
    }
    else {
        if (compare_custom(rule.get_blocked_custom(), custom_res))
            return BLOCKED;
        return ALLOWED;
    }
}

interface_client::result_t interface_client::check(const std::string &url,
        const content_rule &rule, std::string &base_res)
{
    try {
        return do_check(url, rule, base_res);
    }
    catch (std::exception &e) {
        LOG_WARN("Interface communication error: %s", e.what());
        disconnect();
        return COMMUNICATION_ERROR;
    }
}
