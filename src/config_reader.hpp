#ifndef CONFIG_READER_HPP
#define CONFIG_READER_HPP

#include <boost/algorithm/string.hpp>
#include <boost/lexical_cast.hpp>
#include <map>
#include <stdexcept>
#include <string>

class config_reader
{
    public:
        void load(const std::string &filename);

        template<typename T>
        bool get(T &out, const std::string &name);

    private:
        std::map<std::string, std::string> values_;

        void throw_error_at_line(size_t linecnt,
                const std::string &msg = "Syntax error");
};

template<typename T>
inline bool config_reader::get(T &out, const std::string &name)
{
    std::map<std::string, std::string>::const_iterator it(values_.find(name));
    if (it == values_.end())
        return false;

    try {
        out = boost::lexical_cast<T>(it->second);
        return true;
    }
    catch (std::exception &) {
        return false;
    }
}

template<>
inline bool config_reader::get<bool>(bool &out, const std::string &name)
{
    std::map<std::string, std::string>::iterator it(values_.find(name));
    if (it == values_.end())
        return false;

    boost::to_lower(it->second);
    out = it->second == "true" || it->second == "yes"
        || it->second == "on" || it->second  == "1";
    return true;
}

#endif
