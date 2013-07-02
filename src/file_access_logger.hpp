#ifndef FILE_ACCESS_LOGGER_HPP
#define FILE_ACCESS_LOGGER_HPP

#include <fstream>

#include "access_logger.hpp"

class file_access_logger : public access_logger
{
    public:
        void set_filename(const std::string &filename)
        {
            m_filename = filename;
        }

    private:
        void log_string(const std::string &str);

        std::string m_filename;
};

#endif
