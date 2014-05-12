//
//  arpDatabase.cpp
//  arpDatabase
//
//  Created by Pedro Paulo Oliveira Junior on 09/05/14.
//  Copyright (c) 2014 Netfilter. All rights reserved.
//

#include "arpDatabase.hpp"
#include <fstream>

#define FILEARP "/proc/net/arp"
#define ARPUPDATEINTERVAL 60

void arpDatabase::refresh()
{
    std::ifstream infile(FILEARP);
    std::string line;
    m_lastUpdate = time(NULL);
    while (std::getline(infile, line))
    {
        std::istringstream iss(line);
        std::string ip, hw, flags, mac;
        if (!(iss >> ip >> hw >> flags >> mac)) { break; } // error
        m_database[ip] = mac;
    }
}

std::string arpDatabase::getArpFromIp(std::string ip)
{
    if (m_database.find(ip)==m_database.end() || ((time(NULL) - m_lastUpdate)>ARPUPDATEINTERVAL)) {
        refresh();
        return (m_database.find(ip)==m_database.end()) ? "-" : m_database[ip];
    }
    else
    {
        return m_database[ip];
    }
}
