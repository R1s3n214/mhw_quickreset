#include "game_functions.h"

#include "common.h"
#include "memory_scan.h"

using namespace loader;

namespace game_fn {
MainUpdateFn main_update = nullptr;
AcceptQuestFn accept_quest = nullptr;
DepartOnQuestFn depart_on_quest = nullptr;
AbandonQuestFn abandon_quest = nullptr;
QuestMgrFn return_from_quest = nullptr;
QuestMgrFn cancel_quest = nullptr;
QuestMgrFn leave_quest = nullptr;
FindMasterPlayerFn find_master_player = nullptr;
DisplayPopupFn display_popup = nullptr;

namespace {
template<typename Fn>
bool Resolve(const Image &image, const char *name, const char *pattern, int offset, Fn &out) {
  const auto parsed = scan::ParsePattern(pattern);
  for (const auto &code: image.code) {
    if (const auto *match = scan::Find(code, parsed)) {
      out = reinterpret_cast<Fn>(const_cast<uint8_t *>(match + offset));
      LOG(INFO) << kLogPrefix << name << " = 0x" << std::hex << reinterpret_cast<uintptr_t>(match + offset);
      return true;
    }
  }
  LOG(ERR) << kLogPrefix << name << " pattern not found";
  return false;
}
} // namespace

bool ResolveAll(const Image &image) {
  bool ok = true;
  ok &= Resolve(image, "Main::Update", "48 8B 8B 88 F8 0A 00 48 8B 01 FF 50 48", -25, main_update);
  ok &= Resolve(image, "AcceptQuest", "40 53 57 41 57 48 83 EC 50 48 8B D9 45 0F B6 F8", 0, accept_quest);
  ok &= Resolve(image, "DepartOnQuest", "48 8B C4 53 55 48 81 EC 08 02 00 00", 0, depart_on_quest);
  ok &= Resolve(image, "AbandonQuest", "F3 0F 2C C0 F3 0F 11 81 A4 31 01 00", -67, abandon_quest);
  ok &= Resolve(image, "ReturnFromQuest", "40 57 48 83 EC 60 83 79 38 02 48 8B F9", 0, return_from_quest);
  ok &= Resolve(image, "FindMasterPlayer", "49 8B 40 08 48 85 C0 74 06 F6 40 0C 0E 75 02 33 C0", -71, find_master_player);
  if (!ok) {
    return false;
  }

  // In game popup
  Resolve(image, "DisplayPopup", "48 8D 6C 24 F0 48 81 EC 10 01 00 00 80 79 30 00 48 8B D9 0F B6 45 40", -6, display_popup);

  // Experimental function
  Resolve(image, "CancelQuest", "48 81 EC 60 02 00 00 45 33 FF 48 8B D9", -28, cancel_quest);
  Resolve(image, "LeaveQuest", "00 84 C0 0F 84 ? ? ? ? BE B0 9E 51 00", -54, leave_quest);
  return true;
}
} // namespace game_fn
