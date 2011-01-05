#ifndef CONFUSE_WRAPPERS_HPP
#define CONFUSE_WRAPPERS_HPP

#define CPP_CFG_SEC(x, y, z) \
    CFG_SEC(const_cast<char *>(x), (y), (z))
#define CPP_CFG_BOOL(x, y, z) \
    CFG_BOOL(const_cast<char *>(x), (y), (z))
#define CPP_CFG_INT(x, y, z) \
    CFG_INT(const_cast<char *>(x), (y), (z))
#define CPP_CFG_INT_LIST(x, y, z) \
    CFG_INT_LIST(const_cast<char *>(x), const_cast<char *>(reinterpret_cast<const char *>(y)), (z))
#define CPP_CFG_STR(x, y, z) \
    CFG_STR(const_cast<char *>(x), const_cast<char *>(reinterpret_cast<const char *>(y)), (z))
#define CPP_CFG_STR_LIST(x, y, z) \
    CFG_STR_LIST(const_cast<char *>(x), const_cast<char *>(reinterpret_cast<const char *>(y)), (z))

#endif
