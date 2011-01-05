#include <boost/asio.hpp>
#include <fstream>
#include <stdexcept>
#include <string>
#include <sstream>

#include "subnet.hpp"
#include "subnet_lockdown_manager.hpp"

void subnet_lockdown_manager::load(const std::string &filename)
{
    using namespace boost::asio;

    std::ifstream f(filename.c_str());
    if (f.fail())
        throw std::runtime_error("Failed to open subnet lockdown configuration file for reading (make sure it's accessible)");

    f.exceptions(std::ifstream::badbit);
    std::string line;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == ';')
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
            do {
                std::string str;
                iss >> str;
                skipped_.insert(ip::address_v4::from_string(str));
            } while (!iss.eof());
            continue;
        }

        // Read the subnets by user
        else if (type == "USER") {
            std::string user;
            iss >> user;
            if (iss.eof())
                throw std::runtime_error("Expected argument after \"" +  user + '"');
            do {
                std::string str;
                iss >> str;
                user_subnets_[user].push_back(subnet(str));
            } while (!iss.eof());
        }

        // Read the subnets by group
        else if (type == "GROUP") {
            std::string group;
            iss >> group;
            if (iss.eof())
                throw std::runtime_error("Expected argument after \"" +  group + '"');
            do {
                std::string str;
                iss >> str;
                group_subnets_[group].push_back(subnet(str));
            } while (!iss.eof());
        }

        // Anything else is garbage
        else {
            throw std::runtime_error("Unknown rule type \"" + type + '"');
        }
    }
}
