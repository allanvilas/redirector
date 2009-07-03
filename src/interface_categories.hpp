#ifndef INTERFACE_CATEGORIES_HPP
#define INTERFACE_CATEGORIES_HPP

#include <boost/array.hpp>
#include <string>

class interface_categories
{
    public:
        void load(const std::string &str);

        bool is_all_allowed();
        bool is_all_blocked();

        bool should_check_special();
        bool check_special(std::string &bitset);

    private:
        static const int CATEGORY_ALL_ALLOWED = 62;
        static const int CATEGORY_ALL_BLOCKED = 63;
        static const int CATEGORY_PROGRAMS = 65;
        static const int CATEGORY_MUSIC = 66;
        static const int CATEGORY_VIDEOS = 67;

        boost::array<char, 8> cats_;
        bool all_allowed_, all_blocked_;
        bool programs_blocked_, music_blocked_, videos_blocked_;

    friend class interface_client;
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

#endif
