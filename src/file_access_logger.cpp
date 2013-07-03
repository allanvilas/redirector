#include <fstream>

#include "file_access_logger.hpp"

void file_access_logger::log_string(const std::string &str)
{
    std::ofstream f(m_filename.c_str(), std::ofstream::out | std::ofstream::app);
    f << str << std::endl;
}
