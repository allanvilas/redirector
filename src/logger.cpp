#include <cstdarg>
#include <syslog.h>

#include "config.hpp"

#ifdef HAVE_BOOST_THREAD_LOCK_GUARD_HPP
# include <boost/thread/lock_guard.hpp>
#endif

#include "logger.hpp"

logger g_logger;

logger::logger()
{
    openlog(REDIRECTOR_SYSLOG_IDENT, LOG_NDELAY | LOG_PID, LOG_DAEMON);
}

logger::~logger()
{
    closelog();
}

inline void logger::log(int level, const char *fmt, va_list ap)
{
    boost::lock_guard<boost::mutex> lock(mutex_);
    vsyslog(level, fmt, ap);
}

#define declare_log_fn(suffix, level) \
void logger::log_##suffix(const char *fmt, ...) \
{ \
    va_list ap; \
    va_start(ap, fmt); \
    log(level, fmt, ap); \
    va_end(ap); \
}

declare_log_fn(info, LOG_NOTICE)
declare_log_fn(warn, LOG_WARNING)
declare_log_fn(error, LOG_ERR)
declare_log_fn(debug, LOG_DEBUG)
