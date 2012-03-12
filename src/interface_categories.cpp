#include <cassert>
#include <stdexcept>
#include <string>

#include "interface_categories.hpp"
#include "query_result.hpp"

void interface_categories::configure(cfg_t *rule)
{
    cats_.assign(0);
    content_cats_.assign(0);
    local_cats_.assign(0);

    for (size_t i = 0; i < cfg_size(rule, "blocked_categories"); ++i) {
        int cat = cfg_getnint(rule, "blocked_categories", i);
        if (cat < 0 || cat > NUM_CATEGORIES - 1
                || cat == CATEGORY_WHITELIST || cat == CATEGORY_BLACKLIST
                || cat == CATEGORY_ALL_ALLOWED || cat == CATEGORY_ALL_BLOCKED)
            throw std::runtime_error("Bad category number");
        cats_[cat / 8] |= 1 << (cat % 8);
        content_cats_[cat / 8] |= 1 << (cat % 8);
    }

    all_allowed_ = cfg_getbool(rule, "all_allowed");
    all_blocked_ = cfg_getbool(rule, "all_blocked");
    whitelist_set_ = cfg_getbool(rule, "apply_whitelist");
    blacklist_set_ = cfg_getbool(rule, "apply_blacklist");

    if (whitelist_set_) {
        cats_[CATEGORY_WHITELIST / 8] |= 1 << (CATEGORY_WHITELIST % 8);
        local_cats_[CATEGORY_WHITELIST / 8] |= 1 << (CATEGORY_WHITELIST % 8);
    }
    if (blacklist_set_) {
        cats_[CATEGORY_BLACKLIST / 8] |= 1 << (CATEGORY_BLACKLIST % 8);
        local_cats_[CATEGORY_BLACKLIST / 8] |= 1 << (CATEGORY_BLACKLIST % 8);
    }

#ifdef LOG_NO_MATCH_CATEGORIES
    all_cats_.assign(0xff);
    all_cats_[CATEGORY_ALL_ALLOWED / 8] &= ~(1 << (CATEGORY_ALL_ALLOWED % 8));
    all_cats_[CATEGORY_ALL_BLOCKED / 8] &= ~(1 << (CATEGORY_ALL_BLOCKED % 8));
    all_content_cats_.assign(0xff);
    all_content_cats_[CATEGORY_WHITELIST / 8] &= ~(1 << (CATEGORY_WHITELIST % 8));
    all_content_cats_[CATEGORY_BLACKLIST / 8] &= ~(1 << (CATEGORY_BLACKLIST % 8));
    all_content_cats_[CATEGORY_ALL_ALLOWED / 8] &= ~(1 << (CATEGORY_ALL_ALLOWED % 8));
    all_content_cats_[CATEGORY_ALL_BLOCKED / 8] &= ~(1 << (CATEGORY_ALL_BLOCKED % 8));
#endif
}

bool interface_categories::intersects(const uint8_t *bitset, size_t bitset_len, query_result &qr) const
{
    assert(NUM_CATEGORIES % 8 == 0);

    qr.configure(query_result::ALLOWED_NO_MATCH);
    bool blocked = false;

#ifdef LOG_NO_MATCH_CATEGORIES
    std::list<size_t> no_match_cats;
#endif

    size_t list_idx = 0;
    for (size_t byte = 0; byte < NUM_CATEGORIES / 8 && byte < bitset_len; ++byte) {
        for (int bit = 0x01; bit != 0x100; bit <<= 1) {
            if (list_idx == (size_t)CATEGORY_WHITELIST || list_idx == (size_t)CATEGORY_BLACKLIST) {
                ++list_idx;
                continue;
            }
            if (bitset[byte] & bit) {
                if (cats_[byte] & bit) {
                    qr.configure_index(query_result::BLOCKED_MATCH, list_idx);
                    blocked = true;
                }
#ifdef LOG_NO_MATCH_CATEGORIES
                else {
                    no_match_cats.push_back(list_idx);
                }
#endif
            }
            ++list_idx;
        }
    }

#ifdef LOG_NO_MATCH_CATEGORIES
    if (!blocked)
        qr.set_matched_indices(no_match_cats);
#endif

    return blocked;
}
