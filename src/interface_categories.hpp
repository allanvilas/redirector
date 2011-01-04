#ifndef INTERFACE_CATEGORIES_HPP
#define INTERFACE_CATEGORIES_HPP

#include <boost/array.hpp>
#include <stdint.h>
#include <string>

#include "query_result.hpp"

class interface_categories
{
    public:
        static const int NUM_CATEGORIES = 80;

        typedef boost::array<uint8_t, NUM_CATEGORIES / 8> cat_array_t;

        void load(const std::string &str);

        bool is_all_allowed() const;
        bool is_all_blocked() const;

        bool is_binary_ext_blocked() const;
        bool is_audio_ext_blocked() const;
        bool is_video_ext_blocked() const;

        const cat_array_t &get_cats() const;

        bool intersects(const uint8_t *bitset, size_t bitset_len, query_result &qr) const;

        bool is_whitelist_set(const uint8_t *bitset, size_t bitset_len) const;
        bool is_blacklist_set(const uint8_t *bitset, size_t bitset_len) const;

    private:
        static const int CATEGORY_BLACKLIST = 23;
        static const int CATEGORY_WHITELIST = 24;
        static const int CATEGORY_ALL_ALLOWED = 62;
        static const int CATEGORY_ALL_BLOCKED = 63;
        static const int CATEGORY_ALL_EXTS = 64;
        static const int CATEGORY_BINARY_EXT = 65;
        static const int CATEGORY_AUDIO_EXT = 66;
        static const int CATEGORY_VIDEO_EXT = 67;

        mutable cat_array_t cats_;
        bool all_allowed_, all_blocked_;
        bool binary_blocked_, audio_blocked_, video_blocked_;
        bool whitelist_selected_, blacklist_selected_;
};

inline bool interface_categories::is_all_allowed() const
{
    return all_allowed_;
}

inline bool interface_categories::is_all_blocked() const
{
    return all_blocked_;
}

inline bool interface_categories::is_binary_ext_blocked() const
{
    return binary_blocked_;
}

inline bool interface_categories::is_audio_ext_blocked() const
{
    return audio_blocked_;
}

inline bool interface_categories::is_video_ext_blocked() const
{
    return video_blocked_;
}

inline const interface_categories::cat_array_t
&interface_categories::get_cats() const
{
    return cats_;
}

inline bool interface_categories::is_whitelist_set(const uint8_t *bitset, size_t bitset_len) const
{
    if (whitelist_selected_ && bitset_len >= CATEGORY_WHITELIST / 8)
        return bitset[CATEGORY_WHITELIST / 8] & (1 << (CATEGORY_WHITELIST % 8));
    else
        return false;
}

inline bool interface_categories::is_blacklist_set(const uint8_t *bitset, size_t bitset_len) const
{
    if (blacklist_selected_ && bitset_len >= CATEGORY_BLACKLIST / 8)
        return bitset[CATEGORY_BLACKLIST / 8] & (1 << (CATEGORY_BLACKLIST % 8));
    else
        return false;
}

#endif
