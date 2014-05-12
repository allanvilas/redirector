//
//  local_white_blacklists.h
//  redirector
//
//  Created by Pedro Paulo Oliveira Junior on 12/05/14.
//
//

#ifndef __redirector__local_white_blacklists__
#define __redirector__local_white_blacklists__

#include <iostream>
#include "config_manager.hpp"
#include <libnfi/WildcardContentList.h>
#include "query_result.hpp"
#include "content_rule.hpp"

class local_white_blacklists {
private:
    libnfi::WildcardContentList * m_localwhitelist;
    libnfi::WildcardContentList * m_localblacklist;
    
public:
    local_white_blacklists ()
    {
        m_localwhitelist = new libnfi::WildcardContentList();
        m_localblacklist = new libnfi::WildcardContentList();
    };
    ~local_white_blacklists ()
    {
        delete m_localwhitelist;
        delete m_localblacklist;
    }
    void load();
    void checklocal(const std::string &url, const content_rule &rule, query_result &qr);
};
#endif /* defined(__redirector__local_white_blacklists__) */
