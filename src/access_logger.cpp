#include <boost/foreach.hpp>
#include <ctime>
#include <fstream>

#include "access_logger.hpp"
#include "processed_access.hpp"
#include "query_result.hpp"

access_logger g_access_logger;

void access_logger::log(const processed_access &pa, const query_result &qr)
{
    std::ofstream f(m_filename.c_str(), std::ofstream::out | std::ofstream::app);

    f << time(NULL) << ' ' << pa.get_url() << ' ' << qr.result() << ' ';

    if (qr.matched_indices().empty()) {
        f << '-';
    }
    else {
        bool first = true;
        BOOST_FOREACH(size_t idx, qr.matched_indices()) {
            if (first)
                first = false;
            else
                f << ',';
            f << idx;
        }
    }

    f << ' ' << pa.get_src_address().to_string() << ' '
      << (pa.get_src_user().empty() ? "-" : pa.get_src_user()) << ' '
      << (pa.get_matched_group().empty() ? "-" : pa.get_matched_group()) << std::endl;
}
