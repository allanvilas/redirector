#include <boost/asio.hpp>
#include <fstream>
#include <stdexcept>
#include <string>
#include <sstream>

#include "ip_lockdown_manager.hpp"

void ip_lockdown_manager::load(const std::string &filename)
{
    using namespace boost::asio;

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

        // Read the type of the rule
        std::string type;
        iss >> type;
        if (iss.eof())
            throw std::runtime_error("Expected argument after \"" + type + '"');

        // Read the skipped addresses
        if (type == "SKIPPED") {
            while (!iss.eof()) {
                std::string str;
                iss >> str;
                skipped_.insert(ip::address_v4::from_string(str));
            }
            continue;
        }

        // Read the IP associated with the rule
        std::string str;
        iss >> str;
        ip::address_v4 rule_ip(ip::address_v4::from_string(str));
        if (iss.eof())
            throw std::runtime_error("Expected argument after \"" + str + '"');

        // Read user lockdown rules
        if (type == "USER") {
            while (!iss.eof()) {
                iss >> str;
                users_map_[rule_ip].insert(str);
            }
        }

        // Read group lockdown rules
        else if (type == "GROUP") {
            while (!iss.eof()) {
                iss >> str;
                groups_map_[rule_ip].insert(str);
            }
        }

        // Anything else is garbage
        else {
            throw std::runtime_error("Unknown rule type \"" + type + '"');
        }
    }
}
