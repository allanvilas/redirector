#ifndef QUOTA_MANAGER_HPP
#define QUOTA_MANAGER_HPP

#include <map>
#include <stdint.h>
#include <string>

#include "processed_access.hpp"

class quota_manager
{
    public:
        void load(const std::string &filename);
        bool is_over_quota(const processed_access &pa, uint64_t quota) const;

    private:
        std::map<std::string, uint64_t> user_usage_;
        std::map<unsigned long, uint64_t> ip_usage_;
};

#endif
