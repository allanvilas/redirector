#ifndef IP_LOCKDOWN_MANAGER_HPP
#define IP_LOCKDOWN_MANAGER_HPP

#include <boost/asio.hpp>
#include <boost/foreach.hpp>
#include <map>
#include <set>
#include <string>

#include "processed_access.hpp"

class ip_lockdown_manager
{
    public:
        void load(const std::string &filename);
        bool is_blocked(const processed_access &pa);

    private:
        std::set<boost::asio::ip::address_v4> skipped_;
        std::map<boost::asio::ip::address_v4, std::set<std::string> > users_map_;
        std::map<boost::asio::ip::address_v4, std::set<std::string> > groups_map_;
};

inline bool ip_lockdown_manager::is_blocked(const processed_access &pa)
{
    using namespace boost::asio;

    // Check if it's an skipped address
    std::set<ip::address_v4>::const_iterator skipped_it = skipped_.find(pa.get_src_address());
    if (skipped_it != skipped_.end())
        return false;

    // Check if it's one of the allowed users
    std::map<ip::address_v4, std::set<std::string> >::const_iterator it;
    it = users_map_.find(pa.get_src_address());
    if (it != users_map_.end() && it->second.find(pa.get_src_user()) != it->second.end())
        return false;

    // Check if it's one of the allowed groups
    it = groups_map_.find(pa.get_src_address());
    if (it != groups_map_.end()) {
        BOOST_FOREACH(const std::string &group, pa.get_src_groups()) {
            if (it->second.find(group) != it->second.end())
                return false;
        }
    }

    return true;
}

#endif
