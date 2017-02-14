#include <boost/foreach.hpp>
#include <ctime>

#include "access_logger.hpp"
#include "processed_access.hpp"
#include "query_result.hpp"
#include "config_manager.hpp"

access_logger *g_access_logger;

void access_logger::log(const processed_access &pa, const query_result &qr)
{
    std::ostringstream oss;
    struct timeval time_log;
    gettimeofday(&time_log, NULL);
#ifdef LOG_MILISECONDS
    oss << time_log.tv_sec << '.' << time_log.tv_usec << ' ' << pa.get_url() << ' ' << qr.result() << ' ';
#else
    oss << time_log.tv_sec << ' ' << pa.get_url() << ' ' << qr.result() << ' ';
#endif

    if (qr.matched_indices().empty()) {
        oss << '-';
    }
    else {
        bool first = true;
        BOOST_FOREACH(size_t idx, qr.matched_indices()) {
            if (first)
                first = false;
            else
                oss << ',';
            oss << idx;
        }
    }

    oss << ' ' << pa.get_src_address().to_string() << ' '
      << (pa.get_src_user().empty() ? "-" : pa.get_src_user()) << ' '
      << (pa.get_matched_group().empty() ? "-" : pa.get_matched_group());
    
    oss << ' ' << g_config_manager.get_instance_id();

    log_string(oss.str());
}
