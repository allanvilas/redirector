#ifndef PROCESSED_ACCESS_HPP
#define PROCESSED_ACCESS_HPP

#include <boost/asio.hpp>
#include <boost/foreach.hpp>
#include <set>
#include <string>

class processed_access
{
    public:
        processed_access(const std::string &line);

        const std::string &get_url() const;
        const boost::asio::ip::address_v4 &get_src_address() const;

        const std::string &get_src_user() const;
        const std::set<std::string> &get_src_groups() const;
        const std::string &get_matched_group() const;

        void set_src_user(const std::string &user);
        void add_src_group(const std::string &group);
        void set_matched_group(const std::string &group);

    private:
        std::string url_;

        boost::asio::ip::address_v4 src_address_;

        std::string src_user_;

        std::set<std::string> src_groups_;
        std::string matched_group_;
};

inline processed_access::processed_access(const std::string &line)
{
    std::string::size_type space = line.find(' ');
    url_ = line.substr(0, space);

    // Look for the URL scheme, assume "https" if not specified
    // in order to handle how Squid treats CONNECT requests
    std::string::size_type scheme = url_.find("://");
    std::string::size_type first_slash = url_.find('/');
    if (scheme == std::string::npos || first_slash == std::string::npos
            || first_slash != scheme + 1) {
        url_ = "https://" + url_;
        if (url_.size() > 12) {
            std::string::size_type colon = url_.find(":443");
            if (colon != std::string::npos) {
                std::string::size_type next_slash = url_.find('/', 8);
                if (next_slash == std::string::npos || next_slash == colon + 4) {
                    std::string new_url = url_.substr(0, colon);
                    if (next_slash != std::string::npos)
                        new_url += url_.substr(colon + 4);
                    url_ = new_url;
                }
            }
        }
    }

    // Make sure the URL contains a valid path and strip the
    // period from the end of the domain if there's one
    if (url_.size() > 9) {
        std::string::size_type slash = url_.find('/', 9);
        if (slash == std::string::npos) {
            slash = url_.size();
            url_ += '/';
        }
        if (url_[slash - 1] == '.') {
            std::string new_url(url_.substr(0, slash - 1));
            if (slash != url_.size())
                new_url += url_.substr(slash);
            url_ = new_url;
        }
    }

    std::string::size_type slash = line.find('/', space + 1);
    src_address_ = boost::asio::ip::address_v4::from_string(
            line.substr(space + 1, slash - space - 1));

    space = line.find(' ', slash + 1);
    std::string::size_type space2 = line.find(' ', space + 1);
    src_user_ = line.substr(space + 1, space2 - space - 1);
    if (src_user_ == "-")
        src_user_.erase();
}

inline const std::string &processed_access::get_url() const
{
    return url_;
}

inline const boost::asio::ip::address_v4
    &processed_access::get_src_address() const
{
    return src_address_;
}

inline const std::string &processed_access::get_src_user() const
{
    return src_user_;
}

inline const std::set<std::string> &processed_access::get_src_groups() const
{
    return src_groups_;
}

inline const std::string &processed_access::get_matched_group() const
{
    if (!matched_group_.empty())
        return matched_group_;

    // If there's no matched group, find the first "real" group
    // (i.e., not a group starting with a period, which is considered
    // a hidden group)
    BOOST_FOREACH(const std::string &group, src_groups_) {
        if (group[0] != '.')
            return group;
    }

    // If we still couldn't find it, return the hidden group if we
    // have one, or the empty matched group otherwise
    return src_groups_.empty() ? matched_group_ : *src_groups_.begin();
}

inline void processed_access::set_src_user(const std::string &user)
{
    src_user_ = user;
}

inline void processed_access::add_src_group(const std::string &group)
{
    src_groups_.insert(group);
}

inline void processed_access::set_matched_group(const std::string &group)
{
    matched_group_ = group;
}

#endif
