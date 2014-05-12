//
//  local_white_blacklists.cpp
//  redirector
//
//  Created by Pedro Paulo Oliveira Junior on 12/05/14.
//
//

#include "local_white_blacklists.hpp"

void local_white_blacklists::load()
{
#ifdef LOCAL_WHITE_BLACKLISTS
    std::string path = g_config_manager.get_local_list_dir();
    std::string blacklistfile = path + "/blacklist.txt";
    std::string whitelistfile = path + "/whitelist.txt";
    m_localblacklist->read(blacklistfile.c_str());
    m_localwhitelist->read(whitelistfile.c_str());
#endif
}

void local_white_blacklists::checklocal (const std::string &url, const content_rule &rule, query_result &qr)
{
    const interface_categories &bcats = rule.get_base_cats();
    if (bcats.is_blacklist_set()) {
        if (m_localblacklist->find(url.c_str(), url.length())) {
            qr.configure(query_result::BLOCKED_BLACKLIST);
            return;
        }
    }
    if (bcats.is_whitelist_set()) {
        if (m_localwhitelist->find(url.c_str(), url.length())) {
            qr.configure(query_result::ALLOWED_WHITELIST);
            return;
        }
    }
}


