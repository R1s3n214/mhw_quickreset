#include "hooks.h"

#include "common.h"
#include "minhook/MinHook.h"

#include "config.h"
#include "game_functions.h"
#include "input.h"
#include "mhw_game.h"
#include "restarter.h"
#include "singletons.h"

using namespace loader;

namespace {
MhwGame game;
quest::Restarter restarter{game, config::settings};

// ---------------------------------------------------------------- detour

uint64_t MainUpdateDetour(void *main) {
  const double now = static_cast<double>(GetTickCount64()) / 1000.0;
  game.LogChanges();
  restarter.OnUpdate(now);
  if (IsHotkeyTriggered()) {
    config::LoadSettings();
    restarter.OnHotkey(now);
  }
  return game_fn::main_update(main);
}

uint64_t AcceptQuestDetour(void *quest_mgr, int quest_id, uint8_t unk) {
  LOG(INFO) << kLogPrefix << "AcceptQuest(id=" << quest_id << ", unk=" << static_cast<int>(unk) << ")";
  game.quest_mgr = quest_mgr;
  game.accepted_quest_id = quest_id;
  game.accept_arg = unk;
  singletons::StartScan();
  return game_fn::accept_quest(quest_mgr, quest_id, unk);
}

uint64_t DepartOnQuestDetour(void *quest_mgr, uint8_t unk) {
  LOG(INFO) << kLogPrefix << "DepartOnQuest(unk=" << static_cast<int>(unk) << ")";
  game.depart_arg = unk;
  game.depart_recorded = true;
  return game_fn::depart_on_quest(quest_mgr, unk);
}

uint64_t AbandonQuestDetour(void *quest_mgr, uint32_t unk) {
  LOG(INFO) << kLogPrefix << "AbandonQuest(unk=" << unk << ")";
  game.abandon_arg = unk;
  game.abandon_recorded = true;
  config::SaveAbandonArgument(unk);
  return game_fn::abandon_quest(quest_mgr, unk);
}

uint64_t CancelQuestDetour(void *quest_mgr) {
  LOG(INFO) << kLogPrefix << "game called CancelQuest";
  return game_fn::cancel_quest(quest_mgr);
}

uint64_t LeaveQuestDetour(void *quest_mgr) {
  LOG(INFO) << kLogPrefix << "game called LeaveQuest";
  return game_fn::leave_quest(quest_mgr);
}

// ---------------------------------------------------------------- install

template<typename Fn>
bool CreateHook(const char *name, Fn &fn, Fn detour) {
  void *trampoline = nullptr;
  const auto status = MH_CreateHook(reinterpret_cast<void *>(fn), reinterpret_cast<void *>(detour), &trampoline);
  if (status != MH_OK) {
    LOG(ERR) << kLogPrefix << "cannot hook " << name << ": " << MH_StatusToString(status);
    return false;
  }
  fn = reinterpret_cast<Fn>(trampoline);
  return true;
}
} // namespace

bool InstallHooks() {
  if (const auto abandon = config::LoadAbandonArgument()) {
    game.abandon_arg = *abandon;
    game.abandon_recorded = true;
  }

  if (const auto status = MH_Initialize(); status != MH_OK) {
    LOG(ERR) << kLogPrefix << "MH_Initialize failed: " << MH_StatusToString(status);
    return false;
  }

  bool ok = CreateHook("Main::Update", game_fn::main_update, MainUpdateDetour)
            && CreateHook("AcceptQuest", game_fn::accept_quest, AcceptQuestDetour)
            && CreateHook("DepartOnQuest", game_fn::depart_on_quest, DepartOnQuestDetour)
            && CreateHook("AbandonQuest", game_fn::abandon_quest, AbandonQuestDetour);
  if (ok) {
    // For log record
    if (game_fn::cancel_quest) {
      CreateHook("CancelQuest", game_fn::cancel_quest, CancelQuestDetour);
    }
    if (game_fn::leave_quest) {
      CreateHook("LeaveQuest", game_fn::leave_quest, LeaveQuestDetour);
    }

    const auto status = MH_EnableHook(MH_ALL_HOOKS);
    ok = status == MH_OK;
    if (!ok) {
      LOG(ERR) << kLogPrefix << "MH_EnableHook failed: " << MH_StatusToString(status);
    }
  }
  if (!ok) {
    MH_Uninitialize();
  }
  return ok;
}
