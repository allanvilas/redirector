#include <stdexcept>
#include <string>

#include "interface_categories.hpp"

void interface_categories::load(const std::string &str)
{
    if (str.size() != 80)
        throw std::runtime_error("Wrong category bitset size");

    for (int i = 0; i < 8; ++i)
        cats_[i] = 0;

    for (int i = 0; i < 8; ++i) {
        for (int j = 0; j < 8; ++j) {
            if (str[i * 8 + j] == '1')
                cats_[i] |= 1 << j;
        }
    }
}
