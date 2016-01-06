#ifndef QUERY_RESULT_HPP
#define QUERY_RESULT_HPP

#include <list>

#include "config.hpp"

class query_result
{
    public:
        enum result_t
        {
            ALLOWED_NO_RULE = 0,
            ALLOWED_NO_MATCH,
            ALLOWED_WHITELIST,
            ALLOWED_CUSTOM_LIST,
            ALLOWED_ALL_ALLOWED,
            ALLOWED_ON_ERROR_COMMUNICATION,

            BLOCKED_MATCH = 1000,
            BLOCKED_BLACKLIST,
            BLOCKED_CUSTOM_LIST,
            BLOCKED_ALL_BLOCKED,
            BLOCKED_SUBNET_LOCKDOWN,
            BLOCKED_TRAFFIC_QUOTA,
            BLOCKED_TIME_QUOTA,
            BLOCKED_USER_LIMIT_COUNT,

            ERROR_LICENSE = 2000,
            ERROR_COMMUNICATION,
            ERROR_GENERAL
        };

        query_result()
        {
        }

        query_result(result_t result)
            : m_result(result)
        {
        }

        void configure(result_t result)
        {
            m_result = result;
            m_matched_indices.clear();
        }

        void configure_index(result_t result, size_t index)
        {
            m_result = result;
            m_matched_indices.push_back(index);
        }

        result_t result() const
        {
            return m_result;
        }

#ifdef LOG_NO_MATCH_CATEGORIES
        void set_matched_indices(const std::list<size_t> indices)
        {
            m_matched_indices = indices;
        }
#endif

        const std::list<size_t> &matched_indices() const
        {
            return m_matched_indices;
        }

    private:
        result_t m_result;
        std::list<size_t> m_matched_indices;
};

#endif
