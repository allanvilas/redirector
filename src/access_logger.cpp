#include <ctime>
#include <fstream>
#include <string>

#include "access_logger.hpp"
#include "processed_access.hpp"

access_logger g_access_logger;

void access_logger::log(const processed_access &pa, bool blocked,
        const std::string &base_res)
{
    std::ofstream f(filename_.c_str(),
            std::ofstream::out | std::ofstream::app);

    f << time(NULL) << ' ' << pa.get_url() << ' ' << (blocked ? '1' : '0')
      << ' ' << base_res << ' ' << pa.get_src_address().to_string() << ' '
      << (pa.get_src_user().empty() ? "-" : pa.get_src_user()) << ' '
      << (pa.get_matched_group().empty() ? "-" : pa.get_matched_group()) << std::endl;
}
