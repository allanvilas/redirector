#include <cassert>
#include <stdexcept>
#include <string>

#include "interface_categories.hpp"
#include "query_result.hpp"

#define CATS_BYTE(idx) (idx / 8)
#define CATS_BIT(idx) (idx % 8)

#define HAS_CAT(idx) (cats_[CATS_BYTE(idx)] & (1 << CATS_BIT(idx)))
#define ERASE_CAT(idx) (cats_[CATS_BYTE(idx)] &= ~(1 << CATS_BIT(idx)))

void interface_categories::load(const std::string &str)
{
    if (str.size() != static_cast<size_t>(NUM_CATEGORIES))
        throw std::runtime_error("Wrong category bitset size");

    cats_.assign(0);
    for (int i = 0; i < NUM_CATEGORIES / 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            if (str[i * 8 + j] == '1')
                cats_[i] |= 1 << j;
        }
    }

    whitelist_selected_ = HAS_CAT(CATEGORY_WHITELIST);
    blacklist_selected_ = HAS_CAT(CATEGORY_BLACKLIST);

    all_allowed_ = HAS_CAT(CATEGORY_ALL_ALLOWED);
    all_blocked_ = HAS_CAT(CATEGORY_ALL_BLOCKED);
    ERASE_CAT(CATEGORY_ALL_ALLOWED);
    ERASE_CAT(CATEGORY_ALL_BLOCKED);

    if (HAS_CAT(CATEGORY_ALL_EXTS)) {
        binary_blocked_ = audio_blocked_ = video_blocked_ = true;
    }
    else {
        binary_blocked_ = HAS_CAT(CATEGORY_BINARY_EXT);
        audio_blocked_ = HAS_CAT(CATEGORY_AUDIO_EXT);
        video_blocked_ = HAS_CAT(CATEGORY_VIDEO_EXT);
    }
    ERASE_CAT(CATEGORY_ALL_EXTS);
    ERASE_CAT(CATEGORY_BINARY_EXT);
    ERASE_CAT(CATEGORY_AUDIO_EXT);
    ERASE_CAT(CATEGORY_VIDEO_EXT);
}

bool interface_categories::intersects(const uint8_t *bitset, size_t bitset_len,
                                             query_result &qr) const
{
    assert(NUM_CATEGORIES % 8 == 0);

    // We only erase the local lists bits here because we want the bits to be
    // present by the time we compose the send buffer
    ERASE_CAT(CATEGORY_WHITELIST);
    ERASE_CAT(CATEGORY_BLACKLIST);

    qr.configure(query_result::ALLOWED_NO_MATCH);
    bool blocked = false;

    size_t list_idx = 0;
    for (size_t byte = 0; byte < NUM_CATEGORIES / 8 && byte < bitset_len; ++byte) {
        for (int bit = 0x01; bit != 0x100; bit <<= 1) {
            if ((cats_[byte] & bit) && (bitset[byte] & bit)) {
                qr.configure_index(query_result::BLOCKED_MATCH, list_idx);
                blocked = true;
            }
            ++list_idx;
        }
    }

    return blocked;
}
