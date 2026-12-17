#pragma once

#include <cstdint>

#include "restarter.h"

class MhwGame final : public quest::Game {
public:
  // Recorded by hook for resetting quest
  void *quest_mgr = nullptr;
  int accepted_quest_id = -1;
  uint8_t accept_arg = 0;
  uint8_t depart_arg = 0;
  bool depart_recorded = false;
  uint32_t abandon_arg = 0;
  bool abandon_recorded = false;

  int CurrentQuestId() override;
  bool HasPlayer() override;
  bool IsHubStage() override;
  bool IsQuestStage() override;
  bool IsQuestEnding() override;
  bool CanReplay(int quest_id) override;
  bool CanAbandon() override;
  bool SupportsMode(quest::Mode mode) override;

  void SkipQuestEnding() override;
  void CleanUp(quest::Mode mode) override;
  void Return() override;
  void Abandon() override;
  void Accept(int quest_id) override;
  void Depart() override;
  void Notify(const char *message) override;
  void Log(const char *message) override;

  void LogChanges();

private:
  struct State {
    uint32_t phase;
    int quest;
    uint32_t state;
    uint32_t stage;
    bool player;
    bool ending;
    bool operator==(const State &) const = default;
  };

  State last_state_{};

  void LogState(const char *call);
};
