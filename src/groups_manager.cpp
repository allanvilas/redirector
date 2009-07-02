#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include "groups_manager.hpp"
#include "processed_access.hpp"

void groups_manager::load(const std::string &filename)
{
    std::ifstream f(filename.c_str());
    if (f.fail())
        throw std::runtime_error("Failed to open for reading \
(make sure it's accessible)");

    f.exceptions(std::ifstream::badbit);
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty())
            continue;

        std::istringstream iss(line);
        if (iss.eof())
            continue;

        std::string group;
        iss >> group;

        while (!iss.eof()) {
            std::string user;
            iss >> user;
            users_[user] = group;
        }
    }
}

void groups_manager::resolve(processed_access &pa)
{
    const std::string &user(pa.get_src_user());
    if (user.empty())
        return;

    std::map<std::string, std::string>::const_iterator it = users_.find(user);
    if (it != users_.end())
        pa.set_src_group(it->second);
}
