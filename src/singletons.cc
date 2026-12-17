#include "singletons.h"

#include "common.h"
#include "game_image.h"
#include "memory_scan.h"

using namespace loader;

namespace singletons {
std::atomic<void *> area_mgr{nullptr};
std::atomic<void *> player_mgr{nullptr};
std::atomic<void *> gui_mgr{nullptr};
std::atomic<void *> controller{nullptr};

namespace {
std::atomic<bool> scan_started{false};

void FindSingleton(const Image &image, const char *name, std::atomic<void *> &out) {
  const auto safe_read = [](uintptr_t address, uintptr_t &value) {
    SIZE_T read = 0;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void *>(address),
                             &value, sizeof(value), &read) && read == sizeof(value);
  };
  for (const auto &data: image.data) {
    if (const auto object = scan::FindObjectByTypeName(image.all, data, name, safe_read)) {
      LOG(INFO) << kLogPrefix << name << " = 0x" << std::hex << object;
      out = reinterpret_cast<void *>(object);
      return;
    }
  }
  LOG(ERR) << kLogPrefix << name << " not found";
}

DWORD WINAPI ScanThread(LPVOID) {
  const auto started = GetTickCount64();
  const auto image = GetGameImage();
  FindSingleton(image, "sMhArea", area_mgr);
  FindSingleton(image, "sPlayer", player_mgr);
  FindSingleton(image, "sMhGUI", gui_mgr);
  FindSingleton(image, "sMhSteamController", controller);
  LOG(INFO) << kLogPrefix << "singleton scan took " << GetTickCount64() - started << " ms";
  return 0;
}
} // namespace

void StartScan() {
  if (scan_started.exchange(true)) {
    return;
  }
  if (const auto thread = CreateThread(nullptr, 0, ScanThread, nullptr, 0, nullptr)) {
    CloseHandle(thread);
  }
}
} // namespace singletons
