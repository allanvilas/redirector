#ifndef INTERFACE_CATEGORIES_HPP
#define INTERFACE_CATEGORIES_HPP

#include <boost/array.hpp>
#include <confuse.h>
#include <stdint.h>
#include <string>

#include "config.hpp"
#include "query_result.hpp"

class interface_categories
{
    public:
        static const int NUM_CATEGORIES = 80;

        typedef boost::array<uint8_t, NUM_CATEGORIES / 8> cat_array_t;

        void configure(cfg_t *rule);

        const cat_array_t &get_cats() const { return cats_; }
        const cat_array_t &get_content_cats() const { return content_cats_; }
        const cat_array_t &get_local_cats() const { return local_cats_; }

#ifdef LOG_NO_MATCH_CATEGORIES
        const cat_array_t &get_all_cats() const { return all_cats_; }
        const cat_array_t &get_all_content_cats() const { return all_content_cats_; }
#endif

        bool intersects(const uint8_t *bitset, size_t bitset_len, query_result &qr) const;

        bool is_all_allowed() const { return all_allowed_; }
        bool is_all_blocked() const { return all_blocked_; }

        bool is_whitelist_set(const uint8_t *bitset, size_t bitset_len) const;
        bool is_blacklist_set(const uint8_t *bitset, size_t bitset_len) const;
    
        bool is_whitelist_set() const;
        bool is_blacklist_set() const;

    private:
        static const int CATEGORY_BLACKLIST = 23;
        static const int CATEGORY_WHITELIST = 24;
        static const int CATEGORY_ALL_ALLOWED = 62;
        static const int CATEGORY_ALL_BLOCKED = 63;

        mutable cat_array_t cats_, content_cats_, local_cats_;

#ifdef LOG_NO_MATCH_CATEGORIES
        cat_array_t all_cats_, all_content_cats_;
#endif

        bool all_allowed_, all_blocked_;
        bool whitelist_set_, blacklist_set_;
};

inline bool interface_categories::is_whitelist_set(const uint8_t *bitset, size_t bitset_len) const
{
    if (whitelist_set_ && bitset_len >= CATEGORY_WHITELIST / 8)
        return bitset[CATEGORY_WHITELIST / 8] & (1 << (CATEGORY_WHITELIST % 8));
    else
        return false;
}

inline bool interface_categories::is_blacklist_set(const uint8_t *bitset, size_t bitset_len) const
{
    if (blacklist_set_ && bitset_len >= CATEGORY_BLACKLIST / 8)
        return bitset[CATEGORY_BLACKLIST / 8] & (1 << (CATEGORY_BLACKLIST % 8));
    else
        return false;
}


inline bool interface_categories::is_blacklist_set() const
{
    return blacklist_set_;
}

inline bool interface_categories:: is_whitelist_set() const
{
    return whitelist_set_;
}


#endif
