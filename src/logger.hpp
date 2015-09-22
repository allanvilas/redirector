#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <boost/thread/mutex.hpp>
#include <boost/noncopyable.hpp>
#include <cstdarg>

#define LOGGER_LOG_INFO(...) g_logger.log_info(__VA_ARGS__)
#define LOGGER_LOG_WARN(...) g_logger.log_warn(__VA_ARGS__)
#define LOGGER_LOG_ERR(...) g_logger.log_error(__VA_ARGS__)

#ifndef NDEBUG
#define LOGGER_LOG_DEBUG(...) g_logger.log_debug(__VA_ARGS__)
#else
#define LOGGER_LOG_DEBUG(...) {}
#endif



class logger : private boost::noncopyable
{
    public:
        logger();
        ~logger();

        void log_info(const char *fmt, ...) __attribute__((__format__(__printf__, 2, 3)));
        void log_warn(const char *fmt, ...) __attribute__((__format__(__printf__, 2, 3)));
        void log_error(const char *fmt, ...) __attribute__((__format__(__printf__, 2, 3)));
        void log_debug(const char *fmt, ...) __attribute__((__format__(__printf__, 2, 3)));

    private:
        boost::mutex mutex_;

        void log(int level, const char *fmt, va_list ap);
};

extern logger g_logger;

#endif
