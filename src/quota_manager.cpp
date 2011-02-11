#include <boost/asio.hpp>
#include <boost/foreach.hpp>
#include <fstream>
#include <stdexcept>

#include "quota_manager.hpp"

void quota_manager::load(const std::string &filename)
{
    std::ifstream f(filename.c_str());
    if (f.fail())
        throw std::runtime_error("Failed to open quota database file for reading (make sure it's accessible)");

    user_usage_.clear();
    ip_usage_.clear();

    f.exceptions(std::ifstream::badbit);
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == ';')
            continue;

        std::istringstream iss(line);
        if (iss.eof())
            continue;

        // Read the type of the entry
        std::string type;
        iss >> type;
        if (iss.eof())
            throw std::runtime_error("Expected argument after \"" + type + '"');

        // Read the usage per user
        if (type == "USER") {
            std::string user;
            iss >> user;
            if (iss.eof())
                throw std::runtime_error("Expected argument after \"" +  user + '"');
            iss >> user_usage_[user];
        }

        // Read the usage per IP
        else if (type == "IP") {
            std::string ip_str;
            iss >> ip_str;
            if (iss.eof())
                throw std::runtime_error("Expected argument after \"" +  ip_str + '"');
            unsigned long ip = boost::asio::ip::address_v4::from_string(ip_str).to_ulong();
            iss >> ip_usage_[ip];
        }

        // Anything else is garbage
        else {
            throw std::runtime_error("Unknown entry type \"" + type + '"');
        }
    }
}

bool quota_manager::is_over_quota(const processed_access &pa, uint64_t quota) const
{
    uint64_t usage;
    std::map<std::string, uint64_t>::const_iterator it = user_usage_.find(pa.get_src_user());
    if (it == user_usage_.end()) {
        std::map<unsigned long, uint64_t>::const_iterator it2 = ip_usage_.find(pa.get_src_address().to_ulong());
        if (it2 == ip_usage_.end())
            return false;
        usage = it2->second;
    }
    else {
        usage = it->second;
    }
    return usage > quota;
}
