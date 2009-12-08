#ifndef SUBNET_HPP
#define SUBNET_HPP

#include <string>

class subnet
{
    public:
        subnet() {}
        subnet(unsigned long network, unsigned long mask) { load(network, mask); }
        explicit subnet(const std::string &str) { load(str); }

        void load(unsigned long network, unsigned long mask);
        void load(const std::string &str);

        bool matches(unsigned long ip) const { return (ip & m_mask) == m_network; }

        unsigned long network() const { return m_network; }
        unsigned long mask() const { return m_mask; }

    private:
        unsigned long m_network;
        unsigned long m_mask;
};

#endif
