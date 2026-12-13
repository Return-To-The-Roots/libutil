// Copyright (C) 2005 - 2021 Settlers Freaks (sf-team at siedler25.org)
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "LANDiscovery.h"
#include "SocketSet.h"
#include <algorithm>
#include <stdexcept>
#ifdef __APPLE__
#    include <TargetConditionals.h>
#endif
#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE
#    include <ifaddrs.h>
#    include <memory>
#    include <net/if.h>
#endif

LANDiscoveryBase::Magic_t LANDiscoveryBase::Config::makeMagic(const std::string& str)
{
    if(str.empty())
        throw std::invalid_argument("String is empty");
    if(str.length() > sizeof(Magic_t))
        throw std::invalid_argument("String is to long");
    Magic_t result;
    std::fill(result.begin(), result.end(), 0);
    std::copy(str.begin(), str.end(), result.begin());
    return result;
}

LANDiscoveryBase::LANDiscoveryBase(const Config& cfg, bool isServer) : config(cfg), isServer(isServer)
{
    request.getMagic() = cfg.magicQuery;
    request.getVersion() = cfg.version;
}

bool LANDiscoveryBase::start()
{
    if(!socket.create(AF_INET, true))
        return false;

    return socket.bind(isServer ? config.portQuery : config.portResponse, false);
}

void LANDiscoveryBase::stop()
{
    socket.close();
}

bool LANDiscoveryBase::isDataAvailable()
{
    SocketSet set;
    set.add(socket);
    return set.select(0, 0) == 1;
}

void LANDiscoveryBase::broadcast(const void* const buffer, const int len)
{
    PeerAddr addr(!isServer ? config.portQuery : config.portResponse);
#if defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE
    // iOS refuses to send to 255.255.255.255 (EHOSTUNREACH), but allows the broadcast address of a network
    ifaddrs* rawInterfaces = nullptr;
    if(getifaddrs(&rawInterfaces) != 0)
        return;
    struct FreeIfAddrs
    {
        void operator()(ifaddrs* p) const noexcept { freeifaddrs(p); }
    };
    const std::unique_ptr<ifaddrs, FreeIfAddrs> interfaces(rawInterfaces);
    for(const ifaddrs* cur = interfaces.get(); cur; cur = cur->ifa_next)
    {
        if(cur->ifa_addr && cur->ifa_addr->sa_family == AF_INET && cur->ifa_dstaddr && (cur->ifa_flags & IFF_UP)
           && (cur->ifa_flags & IFF_BROADCAST))
        {
            reinterpret_cast<sockaddr_in*>(addr.getAddr())->sin_addr =
              reinterpret_cast<const sockaddr_in*>(cur->ifa_dstaddr)->sin_addr;
            socket.send(buffer, len, addr);
        }
    }
#else
    socket.send(buffer, len, addr);
#endif
}
