// Copyright (C) 2005 - 2021 Settlers Freaks (sf-team at siedler25.org)
//
// SPDX-License-Identifier: GPL-2.0-or-later

#include "System.h"
#include <boost/predef/os.h>
#include <stdexcept>

boost::filesystem::path System::getHomePath()
{
    boost::filesystem::path homePath = getPathFromEnvVar("HOME");
    // Emergency fallback. Should never happen but prevents "~/foo"->"/foo"
    if(homePath.empty())
    {
        assert(false);
        homePath = ".";
    }
    return homePath;
}

std::string System::getUserName()
{
    std::string name = getEnvVar("USER");
#if BOOST_OS_IOS
    // iOS apps have no user name. The app may set USER (e.g. to the device name).
    if(name.empty())
        name = "Player";
#endif
    if(name.empty())
        throw std::runtime_error("Could not get username");
    return name;
}
