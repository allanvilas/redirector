#ifndef ACCESS_LOGGER_HPP
#define ACCESS_LOGGER_HPP

#include <boost/noncopyable.hpp>
#include <string>

#include "processed_access.hpp"
#include "query_result.hpp"

class access_logger : private boost::noncopyable
{
    public:
        void log(const processed_access &pa, const query_result &qr);

    private:
        virtual void log_string(const std::string &str) = 0;
};

extern access_logger *g_access_logger;

#endif
