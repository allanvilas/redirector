#include <boost/asio.hpp>
#include <boost/lexical_cast.hpp>
#include <fstream>
#include <stdexcept>
#include <string>
#include <sstream>

#include "subnet_lockdown_manager.hpp"

subnet_lockdown_manager::subnet_t::subnet_t(const std::string &str)
{
    using namespace boost::asio;

    // Look for the slash
    std::string::size_type slash = str.find('/');
    if (slash == std::string::npos || slash == str.size() - 1)
        throw std::runtime_error("Invalid network specification");

    // Convert the network
    ip::address_v4 addr(ip::address_v4::from_string(str.substr(0, slash)));
    network = addr.to_ulong();

    // Find and validate the CIDR mask
    int cidr_mask = boost::lexical_cast<int>(str.substr(slash + 1));
    if (cidr_mask < 0 || cidr_mask > 32)
        throw std::runtime_error("Invalid netmask specification");

    // Convert it to the binary format
    mask = 0;
    for (int i = 0; i < cidr_mask; ++i)
        mask |= 1 << (31 - i);

    // Make sure the network matches the netmask perfectly
    if ((network & mask) != network)
        throw std::runtime_error("Network does not match netmask");
}

void subnet_lockdown_manager::load(const std::string &filename)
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
                user_subnets_[user].push_back(subnet_t(str));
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
                group_subnets_[group].push_back(subnet_t(str));
            } while (!iss.eof());
        }

        // Anything else is garbage
        else {
            throw std::runtime_error("Unknown rule type \"" + type + '"');
        }
    }
}
