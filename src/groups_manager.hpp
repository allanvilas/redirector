#ifndef GROUPS_H
#define GROUPS_H

#include <map>
#include <string>

#include "processed_access.hpp"

class groups_manager
{
    public:
        void load(const std::string &filename);
        void resolve(processed_access &pa);

    private:
        std::map<std::string, std::string> users_;

        void unescape_spaces(std::string &name);
};

inline void groups_manager::resolve(processed_access &pa)
{
    std::map<std::string, std::string>::const_iterator it = users_.find(pa.get_src_user());
    if (it != users_.end())
        pa.set_src_group(it->second);
}

#endif
