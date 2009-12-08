#ifndef BLOCK_PAGE_MANAGER_HPP
#define BLOCK_PAGE_MANAGER_HPP

#include <boost/foreach.hpp>
#include <boost/optional.hpp>
#include <map>
#include <string>

#include "processed_access.hpp"

class block_page_manager
{
    public:
        void load(const std::string &filename);
        boost::optional<const std::string &> get_page(const processed_access &pa);

    private:
        typedef std::map<std::string, std::string> page_map_t;

        page_map_t user_pages_;
        page_map_t group_pages_;
};

inline boost::optional<const std::string &> block_page_manager::get_page(const processed_access &pa)
{
    // Check for a page for this user
    page_map_t::const_iterator it = user_pages_.find(pa.get_src_user());
    if (it != user_pages_.end())
        return boost::optional<const std::string &>(it->second);

    // Check for a page for this group
    BOOST_FOREACH(const std::string &group, pa.get_src_groups()) {
        it = group_pages_.find(group);
        if (it != group_pages_.end())
            return boost::optional<const std::string &>(it->second);
    }

    return boost::optional<const std::string &>();
}

#endif
