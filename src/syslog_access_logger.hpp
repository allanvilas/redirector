#ifndef SYSLOG_ACCESS_LOGGER_HPP
#define SYSLOG_ACCESS_LOGGER_HPP

#include "access_logger.hpp"

class syslog_access_logger : public access_logger
{
    public:
        void set_facility(int facility)
        {
            m_facility = facility;
        }

        void set_priority(int priority)
        {
            m_priority = priority;
        }

    private:
        void log_string(const std::string &str);

        int m_facility, m_priority;
};

#endif
