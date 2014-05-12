//
//  arpDatabase.h
//  arpDatabase
//
//  Created by Pedro Paulo Oliveira Junior on 09/05/14.
//  Copyright (c) 2014 Netfilter. All rights reserved.
//

#ifndef __arpDatabase__arpDatabase__
#define __arpDatabase__arpDatabase__

#include <iostream>
#include <map>
#include <vector>
#include <sstream>
#include <time.h>



class arpDatabase {
    std::map<std::string, std::string> m_database;
    time_t m_lastUpdate;
    
public:
    arpDatabase ()
    :m_lastUpdate(0) { };
    void refresh ();
    std::string getArpFromIp (std::string ip);
    
};

#endif /* defined(__arpDatabase__arpDatabase__) */
