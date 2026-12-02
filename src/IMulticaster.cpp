/*
 * IMulticaster.cpp
 *
 *  Created on: 23-Aug-2026
 *      Author: Vinod Malviya
 */




#include "IMulticaster.h"
#include "LinuxMulticaster.h"
#include "WindowsMulticaster.h"
#include "Logger.h"
#include <memory>

std::unique_ptr<IMulticaster> IMulticaster::create(const std::string& ip, int port) {
#ifdef _WIN32
    LOG_INFO("Creating Windows Multicaster implementation");
    return std::make_unique<WindowsMulticaster>(ip, port);
#else
    LOG_INFO("Creating Linux Multicaster implementation");
    return std::make_unique<LinuxMulticaster>(ip, port);
#endif
}
