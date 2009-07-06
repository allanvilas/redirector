#ifndef INTERFACE_CATEGORIES_HPP
#define INTERFACE_CATEGORIES_HPP

#include <boost/array.hpp>
#include <string>

class interface_categories
{
    public:
        static const int NUM_CATEGORIES = 80;
        static const int NUM_SELECTABLE_CATEGORIES = 64;

        typedef boost::array<char, NUM_SELECTABLE_CATEGORIES / 8> cat_array_t;

        void load(const std::string &str);

        bool is_all_allowed() const;
        bool is_all_blocked() const;

        bool is_binary_ext_blocked() const;
        bool is_audio_ext_blocked() const;
        bool is_video_ext_blocked() const;

        const cat_array_t &get_cats() const;

    private:
        static const int CATEGORY_ALL_ALLOWED = 62;
        static const int CATEGORY_ALL_BLOCKED = 63;
        static const int CATEGORY_ALL_EXTS = 64;
        static const int CATEGORY_BINARY_EXT = 65;
        static const int CATEGORY_AUDIO_EXT = 66;
        static const int CATEGORY_VIDEO_EXT = 67;

        cat_array_t cats_;
        bool all_allowed_, all_blocked_;
        bool binary_blocked_, audio_blocked_, video_blocked_;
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

#endif
