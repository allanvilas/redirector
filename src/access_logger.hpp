#ifndef ACCESS_LOGGER_HPP
#define ACCESS_LOGGER_HPP

#include <boost/noncopyable.hpp>
#include <string>

#include "processed_access.hpp"
#include "query_result.hpp"

class access_logger : private boost::noncopyable
{
    public:
        void set_filename(const std::string &filename)
        {
            m_filename = filename;
        }

        void log(const processed_access &pa, const query_result &qr);

    private:
        std::string m_filename;
};

extern access_logger g_access_logger;

#endif
