#include "mhw_game.h"

#include "common.h"
#include "game_functions.h"
#include "singletons.h"

using namespace loader;

namespace {
constexpr size_t kEndTimer = 0x13198;

uint32_t Stage() {
  void *mgr = singletons::area_mgr;
  return mgr ? Read<uint32_t>(mgr, 0xD328) : 0;
}
} // namespace

// ---------------------------------------------------------------- read status

int MhwGame::CurrentQuestId() { return quest_mgr ? Read<int>(quest_mgr, 0x4C) : -1; }

bool MhwGame::HasPlayer() {
  void *mgr = singletons::player_mgr;
  return mgr && game_fn::find_master_player(mgr);
}

bool MhwGame::IsHubStage() {
  switch (Stage()) {
    case 301:
    case 302:
    case 303:
    case 305:
    case 306:
      return true;
    default:
      return false;
  }
}

bool MhwGame::IsQuestStage() {
  // 1xx ??, 2xx arena, 4xx special; 3xx hub, 5xx training
  const uint32_t stage = Stage();
  return (stage >= 100 && stage < 300) || (stage >= 400 && stage < 500);
}

bool MhwGame::IsQuestEnding() {
  return Read<bool>(quest_mgr, kEndTimer + 0x10) && Read<float>(quest_mgr, kEndTimer + 0x08) > 0;
}

bool MhwGame::CanReplay(int quest_id) { return accepted_quest_id == quest_id && depart_recorded; }
bool MhwGame::CanAbandon() { return abandon_recorded; }

bool MhwGame::SupportsMode(quest::Mode mode) {
  switch (mode) {
    case quest::Mode::kViaHub:
    case quest::Mode::kDirect:
      return true;
    case quest::Mode::kDirectCancel:
      return game_fn::cancel_quest != nullptr;
    case quest::Mode::kDirectLeave:
      return game_fn::leave_quest != nullptr;
  }
  return false;
}

// ---------------------------------------------------------------- Operations

void MhwGame::SkipQuestEnding() {
  // SharpPluginLoader : Quest.QuestEndTimer.SetToEnd()：Time = MaxTime
  auto *timer = static_cast<char *>(quest_mgr) + kEndTimer;
  *reinterpret_cast<float *>(timer + 0x08) = *reinterpret_cast<float *>(timer + 0x0C);
}

void MhwGame::CleanUp(quest::Mode mode) {
  if (mode == quest::Mode::kDirectCancel) {
    LogState("CancelQuest");
    game_fn::cancel_quest(quest_mgr);
  } else if (mode == quest::Mode::kDirectLeave) {
    LogState("LeaveQuest");
    game_fn::leave_quest(quest_mgr);
  }
}

void MhwGame::Return() {
  LogState("ReturnFromQuest");
  game_fn::return_from_quest(quest_mgr);
}

void MhwGame::Abandon() {
  LogState("AbandonQuest");
  game_fn::abandon_quest(quest_mgr, abandon_arg);
}

void MhwGame::Accept(int quest_id) {
  LogState("AcceptQuest");
  game_fn::accept_quest(quest_mgr, quest_id, accept_arg);
}

void MhwGame::Depart() {
  LogState("DepartOnQuest");
  game_fn::depart_on_quest(quest_mgr, depart_arg);
}

void MhwGame::Notify(const char *message) {
  Log(message);
  void *gui = singletons::gui_mgr;
  if (gui && game_fn::display_popup && HasPlayer()) {
    game_fn::display_popup(gui, message, 3.0f, 0.0f, false, 0.0f, 0.0f);
  }
}

// ---------------------------------------------------------------- log

void MhwGame::Log(const char *message) { LOG(INFO) << kLogPrefix << message; }

void MhwGame::LogChanges() {
  if (!quest_mgr) {
    return;
  }
  const State state{
    Read<uint32_t>(quest_mgr, 0x38), CurrentQuestId(), Read<uint32_t>(quest_mgr, 0x54),
    Stage(), HasPlayer(), IsQuestEnding()
  };
  if (state == last_state_) {
    return;
  }
  last_state_ = state;
  LOG(INFO) << kLogPrefix
    << "state: phase=" << state.phase
    << " quest=" << state.quest
    << " state=" << state.state
    << " stage=" << state.stage
    << " player=" << state.player
    << " ending=" << state.ending;
}

void MhwGame::LogState(const char *call) {
  LOG(INFO) << kLogPrefix
    << "calling " << call << ", phase=" << Read<uint32_t>(quest_mgr, 0x38)
    << " quest=" << CurrentQuestId()
    << " state=" << Read<uint32_t>(quest_mgr, 0x54)
    << " stage=" << Stage();
}
