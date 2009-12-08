#include <boost/asio.hpp>
#include <boost/lexical_cast.hpp>
#include <string>

#include "subnet.hpp"

void subnet::load(unsigned long network, unsigned long mask)
{
    m_network = network;
    m_mask = mask;
}

void subnet::load(const std::string &str)
{
    using namespace boost::asio;

    // Look for the slash
    std::string::size_type slash = str.find('/');
    if (slash == std::string::npos || slash == str.size() - 1)
        throw std::runtime_error("Invalid network specification");

    // Convert the network
    ip::address_v4 addr(ip::address_v4::from_string(str.substr(0, slash)));
    m_network = addr.to_ulong();

    // Find and validate the CIDR mask
    int cidr_mask = boost::lexical_cast<int>(str.substr(slash + 1));
    if (cidr_mask < 0 || cidr_mask > 32)
        throw std::runtime_error("Invalid netmask specification");

    // Convert it to the binary format
    m_mask = 0;
    for (int i = 0; i < cidr_mask; ++i)
        m_mask |= 1 << (31 - i);

    // Make sure the network matches the netmask perfectly
    if ((m_network & m_mask) != m_network)
        throw std::runtime_error("Network does not match netmask");
}
