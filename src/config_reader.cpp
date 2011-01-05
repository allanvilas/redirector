#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include <fstream>
#include <stdexcept>
#include <string>

#include "config_reader.hpp"

void config_reader::throw_error_at_line(size_t linecnt, const std::string &msg)
{
    throw std::runtime_error(msg + " at line "
            + boost::lexical_cast<std::string>(linecnt));
}

void config_reader::load(const std::string &filename)
{
    std::ifstream f(filename.c_str());
    if (!f.is_open())
        throw std::runtime_error("Failed to open configuration file for reading (make sure it's accessible)");

    std::string line, section;
    size_t linecnt = 0;
    while (getline(f, line)) {
        ++linecnt;

        boost::trim(line);
        if (line.empty() || line[0] == ';')
            continue;

        std::string::size_type separator = line.find(' ');
        if (separator == std::string::npos || separator == 0
                || separator == line.size() - 1)
            throw_error_at_line(linecnt);

        std::string key = line.substr(0, separator);
        std::string value = line.substr(separator + 1);
        boost::trim(key);
        boost::trim(value);
        if (key.empty() || value.empty())
            throw_error_at_line(linecnt);

        boost::to_lower(key);
        values_[key] = value;
    }
}
