#include <fstream>
#include <stdexcept>
#include <string>
#include <sstream>

#include "block_page_manager.hpp"

void block_page_manager::load(const std::string &filename)
{
    std::ifstream f(filename.c_str());
    if (f.fail())
        throw std::runtime_error("Failed to open block pages configuration file for reading (make sure it's accessible)");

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

        // Read the block pages by user
        if (type == "USER") {
            std::string user;
            iss >> user;
            if (iss.eof())
                throw std::runtime_error("Expected argument after \"" +  user + '"');
            iss >> user_pages_[user];
        }

        // Read the block pages by group
        else if (type == "GROUP") {
            std::string group;
            iss >> group;
            if (iss.eof())
                throw std::runtime_error("Expected argument after \"" +  group + '"');
            iss >> group_pages_[group];
        }

        // Anything else is garbage
        else {
            throw std::runtime_error("Unknown rule type \"" + type + '"');
        }
    }
}
