#ifndef ACCESS_LOGGER_HPP
#define ACCESS_LOGGER_HPP

#include <boost/noncopyable.hpp>
#include <string>

#include "processed_access.hpp"

class access_logger : private boost::noncopyable
{
    public:
        void set_filename(const std::string &filename);

        void log(const processed_access &pa, bool blocked,
                const std::string &base_res);

    private:
        std::string filename_;
};

extern access_logger g_access_logger;

inline void access_logger::set_filename(const std::string &filename)
{
    filename_ = filename;
}

#endif
