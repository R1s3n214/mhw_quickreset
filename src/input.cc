#include "input.h"

#include "common.h"
#include "config.h"
#include "singletons.h"

namespace {
bool IsGameFocused() {
  DWORD process = 0;
  GetWindowThreadProcessId(GetForegroundWindow(), &process);
  return process == GetCurrentProcessId();
}
} // namespace

bool IsHotkeyTriggered() {
  const bool keyboard = config::keyboard_chord.Update([](uint32_t key) {
    return (GetAsyncKeyState(static_cast<int>(key)) & 0x8000) != 0;
  });
  void *pad = singletons::controller;
  const uint32_t buttons = pad ? Read<uint32_t>(pad, 0x198) : 0;
  const bool gamepad = config::controller_chord.Update([buttons](uint32_t button) {
    return (buttons & button) != 0;
  });
  return (keyboard && IsGameFocused()) || gamepad;
}
