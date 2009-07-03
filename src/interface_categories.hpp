#ifndef INTERFACE_CATEGORIES_HPP
#define INTERFACE_CATEGORIES_HPP

#include <boost/array.hpp>
#include <string>

class interface_categories
{
    public:
        static const int NUM_SELECTABLE_CATEGORIES = 64;

        typedef boost::array<char, NUM_SELECTABLE_CATEGORIES / 8> cat_array_t;

        void load(const std::string &str);

        bool is_all_allowed();
        bool is_all_blocked();

        bool should_check_special();
        bool check_special(std::string &bitset);

        const cat_array_t &get_cats() const;

    private:
        static const int CATEGORY_ALL_ALLOWED = 62;
        static const int CATEGORY_ALL_BLOCKED = 63;
        static const int CATEGORY_PROGRAMS = 65;
        static const int CATEGORY_MUSIC = 66;
        static const int CATEGORY_VIDEOS = 67;

        cat_array_t cats_;
        bool all_allowed_, all_blocked_;
        bool programs_blocked_, music_blocked_, videos_blocked_;
};

inline bool interface_categories::is_all_allowed()
{
    return all_allowed_;
}

inline bool interface_categories::is_all_blocked()
{
    return all_blocked_;
}

inline bool interface_categories::should_check_special()
{
    return programs_blocked_ || music_blocked_ || videos_blocked_;
}

inline const interface_categories::cat_array_t
&interface_categories::get_cats() const
{
    return cats_;
}

#endif
