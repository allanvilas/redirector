#include <boost/asio.hpp>
#include <boost/lexical_cast.hpp>
#include <list>
#include <stdexcept>
#include <string>

#include "subnet_content_rule.hpp"

void subnet_content_rule::load(std::list<std::string> &args)
{
    require_args(args, 1);

    std::string::size_type slash = args.front().find('/');
    if (slash == std::string::npos || slash == args.front().size() - 1)
        throw std::runtime_error("Invalid network specification");

    boost::asio::ip::address_v4 addr(boost::asio::ip::address_v4::from_string(
                args.front().substr(0, slash)));
    network_ = addr.to_ulong();

    int cidr_mask(boost::lexical_cast<int>(args.front().substr(slash + 1)));
    if (cidr_mask < 0 || cidr_mask > 32)
        throw std::runtime_error("Invalid netmask specification");

    mask_ = 0;
    for (int i = 0; i < cidr_mask; ++i)
        mask_ |= 1 << (31 - i);

    unsigned long new_network = network_ & mask_;
    if (new_network != network_)
        throw std::runtime_error("Network does not match netmask");

    args.pop_front();
    load_base(args);
}
