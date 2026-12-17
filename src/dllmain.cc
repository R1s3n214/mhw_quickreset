#include "common.h"
#include "config.h"
#include "game_functions.h"
#include "game_image.h"
#include "hooks.h"

using namespace loader;

namespace {
bool Attach(HMODULE module) {
  config::Load(module);
  if (!game_fn::ResolveAll(GetGameImage())) {
    return false;
  }
  if (!InstallHooks()) {
    return false;
  }

  LOG(INFO) << kLogPrefix << "loaded";
  return true;
}
} // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
  if (reason != DLL_PROCESS_ATTACH) {
    return TRUE;
  }
  DisableThreadLibraryCalls(module);
  return Attach(module) ? TRUE : FALSE;
}
