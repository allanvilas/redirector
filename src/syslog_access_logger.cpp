#include <syslog.h>

#include "syslog_access_logger.hpp"

void syslog_access_logger::log_string(const std::string &str)
{
    syslog(m_priority | m_facility, "%s", str.c_str());
}
