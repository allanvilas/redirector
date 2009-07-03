#include <boost/system/error_code.hpp>
#include <boost/asio.hpp>
#include <algorithm>
#include <iostream>
#include <string>

#include "config.hpp"
#include "config_manager.hpp"
#include "content_rule.hpp"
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

interface_client::result_t interface_client::check(const std::string &url,
        const content_rule &rule, std::string &base_res)
{
    // TODO Check for extension block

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
    if (streambuf_.size() == 4) {
        char res[4];
        in.read(res, 4);
        if (res[0] == 'E' && res[1] == 'X' && res[2] == 'P' && res[3] == 'L')
            return LICENSE_ISSUE;
        else
            return COMMUNICATION_ERROR;
    }

    // Now we need exactly 86 bytes for the protocol
    else if (streambuf_.size() != 4 + 2
            + content_rule::NUM_CUSTOM_LISTS / 4
            + interface_categories::NUM_SELECTABLE_CATEGORIES / 4) {
        disconnect();
        return COMMUNICATION_ERROR;
    }

    // Fetch the return value and the bitsets
    char res[4];
    std::string custom_res;
    in.read(res, 4);
    getline(in, base_res, '*');
    getline(in, custom_res, '\v');
    if (base_res.size() != interface_categories::NUM_SELECTABLE_CATEGORIES / 4
            || custom_res.size() != content_rule::NUM_CUSTOM_LISTS / 4) {
        LOG_WARN("Interface protocol mismatch");
        disconnect();
        return COMMUNICATION_ERROR;
    }

    // TODO Check the custom lists

    // If it's blocked, check the allowed custom lists
    if (res[0] == 'B' && res[1] == 'L' && res[2] == 'O' && res[3] == 'Q') {
        return BLOCKED;
    }

    // Otherwise check the blocked custom lists
    else {
        return ALLOWED;
    }
}
