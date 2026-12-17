#pragma once

#include <atomic>

namespace singletons {
extern std::atomic<void *> area_mgr;
extern std::atomic<void *> player_mgr;
extern std::atomic<void *> gui_mgr;
extern std::atomic<void *> controller;

void StartScan();
} // namespace singletons
