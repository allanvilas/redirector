#ifndef GROUPS_H
#define GROUPS_H

#include <boost/foreach.hpp>
#include <list>
#include <map>
#include <string>

#include "processed_access.hpp"

class groups_manager
{
    public:
        void load(const std::string &filename);
        void resolve(processed_access &pa);

    private:
        typedef std::map<std::string, std::list<std::string> > users_map_t;
        users_map_t users_;

        void unescape_spaces(std::string &name);
};

inline void groups_manager::resolve(processed_access &pa)
{
    users_map_t::const_iterator it = users_.find(pa.get_src_user());
    if (it != users_.end()) {
        BOOST_FOREACH(const std::string &group, it->second)
            pa.add_src_group(group);
    }
}

#endif
