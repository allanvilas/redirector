//
//  local_white_blacklists.cpp
//  redirector
//
//  Created by Pedro Paulo Oliveira Junior on 12/05/14.
//
//
#include <boost/algorithm/string.hpp>
#include "local_white_blacklists.hpp"
#include "logger.hpp"

void local_white_blacklists::load()
{
#ifdef LOCAL_WHITE_BLACKLISTS
    std::string path = g_config_manager.get_local_list_dir();
    std::string blacklistfile = path + "/blacklist.txt";
    std::string whitelistfile = path + "/whitelist.txt";
    try {
    m_localblacklist->read(blacklistfile.c_str());
    m_localwhitelist->read(whitelistfile.c_str());
    } catch (...) {
      LOGGER_LOG_WARN ("Could not open local list at path %s",path.c_str());
    } 
#endif
}

void local_white_blacklists::checklocal (const std::string &url, const content_rule &rule, query_result &qr)
{
    const interface_categories &bcats = rule.get_base_cats();
    std::string urlUpper = url;
    boost::to_upper(urlUpper);

    // Check whitelist first and then blacklist
    // This way we can produce the behavior of blocking everything but some sites
    //
    if (bcats.is_whitelist_set()) {
        if (m_localwhitelist->find(urlUpper.c_str(), urlUpper.length())) {
            qr.configure(query_result::ALLOWED_WHITELIST);
            return;
        }
    }

    if (bcats.is_blacklist_set()) {
        if (m_localblacklist->find(urlUpper.c_str(), urlUpper.length())) {
            qr.configure(query_result::BLOCKED_BLACKLIST);
            return;
        }
    }

}


