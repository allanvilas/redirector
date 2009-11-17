#ifndef SUBNET_LOCKDOWN_MANAGER_HPP
#define SUBNET_LOCKDOWN_MANAGER_HPP

#include <boost/asio.hpp>
#include <boost/foreach.hpp>
#include <list>
#include <map>
#include <set>
#include <string>

#include "processed_access.hpp"

class subnet_lockdown_manager
{
    public:
        void load(const std::string &filename);
        bool is_blocked(const processed_access &pa);

    private:
        struct subnet_t {
            unsigned long network;
            unsigned long mask;

            subnet_t(const std::string &str);
        };

        typedef std::map<std::string, std::list<subnet_t> > subnet_map_t;

        std::set<boost::asio::ip::address_v4> skipped_;
        subnet_map_t user_subnets_;
        subnet_map_t group_subnets_;
};

inline bool subnet_lockdown_manager::is_blocked(const processed_access &pa)
{
    // Check if the address is skipped
    if (skipped_.find(pa.get_src_address()) != skipped_.end())
        return false;

    // Check if there's a restriction for this user name
    subnet_map_t::const_iterator it = user_subnets_.find(pa.get_src_user());
    if (it != user_subnets_.end()) {
        unsigned long src_ip = pa.get_src_address().to_ulong();
        BOOST_FOREACH(const subnet_t &subnet, it->second) {
            if ((src_ip & subnet.mask) == subnet.network)
                return false;
        }
        return true;
    }

    // Check if there's a restriction for this group name
    BOOST_FOREACH(const std::string &group, pa.get_src_groups()) {
        it = group_subnets_.find(group);
        if (it != group_subnets_.end()) {
            unsigned long src_ip = pa.get_src_address().to_ulong();
            BOOST_FOREACH(const subnet_t &subnet, it->second) {
                if ((src_ip & subnet.mask) == subnet.network)
                    return false;
            }
            return true;
        }
    }

    return false;
}

#endif
