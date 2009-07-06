#include <stdexcept>
#include <string>

#include "interface_categories.hpp"

void interface_categories::load(const std::string &str)
{
    if (str.size() != static_cast<size_t>(NUM_CATEGORIES))
        throw std::runtime_error("Wrong category bitset size");

    for (int i = 0; i < NUM_SELECTABLE_CATEGORIES / 8; ++i)
        cats_[i] = 0;

    for (int i = 0; i < NUM_SELECTABLE_CATEGORIES / 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            if (str[i * 8 + j] == '1')
                cats_[i] |= 1 << j;
        }
    }

    all_allowed_ = str[CATEGORY_ALL_ALLOWED] == '1';
    all_blocked_ = str[CATEGORY_ALL_BLOCKED] == '1';

    if (str[CATEGORY_ALL_EXTS] == '1') {
        binary_blocked_ = audio_blocked_ = video_blocked_ = true;
    }
    else {
        binary_blocked_ = str[CATEGORY_BINARY_EXT] == '1';
        audio_blocked_ = str[CATEGORY_AUDIO_EXT] == '1';
        video_blocked_ = str[CATEGORY_VIDEO_EXT] == '1';
    }
}
