#pragma once

#include <optional>

namespace quest {
enum class Mode {
  kViaHub = 0,
  // experimental feature: how to clean current quest
  kDirect = 1,       // no clean
  kDirectCancel = 2, // CancelQuest
  kDirectLeave = 3,  // LeaveQuest
};

struct Settings {
  Mode mode = Mode::kViaHub;
  bool use_abandon = false;
  double quest_settle_seconds = 1;
  double hub_settle_seconds = 3;
  double depart_delay_seconds = 2;
  double step_timeout_seconds = 120;
  double direct_delay_seconds = 0.5;
};

// Game status and operation
class Game {
public:
  virtual ~Game() = default;
  virtual int CurrentQuestId() = 0;
  virtual bool HasPlayer() = 0;
  virtual bool IsHubStage() = 0;
  virtual bool IsQuestStage() = 0;
  virtual bool IsQuestEnding() = 0;
  virtual bool CanReplay(int quest_id) = 0;
  virtual bool CanAbandon() = 0;

  virtual bool SupportsMode(Mode mode) = 0;

  virtual void SkipQuestEnding() = 0;
  virtual void CleanUp(Mode mode) = 0;
  virtual void Return() = 0;
  virtual void Abandon() = 0;
  virtual void Accept(int quest_id) = 0;
  virtual void Depart() = 0;

  virtual void Notify(const char *message) = 0; // log and popup
  virtual void Log(const char *message) = 0;    // only log
};

class Restarter {
public:
  enum class Step {
    kIdle,
    kWaitForHub,
    kWaitForDepart,
    kWaitForEnter,
    kDirectAccept,
    kDirectDepart,
    kWaitForReload
  };

  Restarter(Game &game, const Settings &settings)
    : game_(game), settings_(settings) {
  }

  Step step() const { return step_; }

  void OnHotkey(double now) {
    if (step_ == Step::kIdle) {
      Start(now);
    } else {
      Stop("Quest restart cancelled");
    }
  }

  // Be called each frame
  void OnUpdate(double now) {
    if (!InQuest()) {
      quest_since_.reset();
    } else if (!quest_since_) {
      quest_since_ = now;
    }

    if (step_ == Step::kIdle) {
      return;
    }

    if (now - step_started_ > settings_.step_timeout_seconds) {
      step_ = Step::kIdle;
      game_.Log("Quest restart timed out");
      return;
    }

    if (step_ == Step::kWaitForHub) {
      if (game_.IsQuestEnding()) {
        game_.SkipQuestEnding();
      }
      if (!HeldFor(now, InHub() && game_.CurrentQuestId() != quest_id_,
                   settings_.hub_settle_seconds)) {
        return;
      }
      GoTo(Step::kWaitForDepart, now);
      game_.Accept(quest_id_);
    } else if (step_ == Step::kWaitForDepart) {
      if (!HeldFor(now, InHub() && game_.CurrentQuestId() == quest_id_,
                   settings_.depart_delay_seconds)) {
        return;
      }
      GoTo(Step::kWaitForEnter, now);
      game_.Depart();
    } else if (step_ == Step::kWaitForEnter) {
      if (quest_since_ && game_.CurrentQuestId() == quest_id_) {
        Finish();
      }
    } else {
      UpdateDirect(now);
    }
  }

private:
  void UpdateDirect(double now) {
    if (step_ == Step::kWaitForReload) {
      if (!InField()) {
        unloaded_ = true;
      } else if (unloaded_ && quest_since_ && game_.CurrentQuestId() == quest_id_) {
        Finish();
      }
      return;
    }

    if (InHub()) {
      GoTo(Step::kWaitForHub, now);
      return;
    }

    if (step_ == Step::kDirectAccept) {
      if (!HeldFor(now, InField(), settings_.direct_delay_seconds)) {
        return;
      }
      GoTo(Step::kDirectDepart, now);
      game_.Accept(quest_id_);
    } else {
      if (!HeldFor(now, InField() && game_.CurrentQuestId() == quest_id_,
                   settings_.direct_delay_seconds)) {
        return;
      }
      GoTo(Step::kWaitForReload, now);
      unloaded_ = false;
      game_.Depart();
    }
  }

  void Finish() {
    step_ = Step::kIdle;
    game_.Notify("Quest restarted");
  }

  void Start(double now) {
    if (!quest_since_ || now - *quest_since_ < settings_.quest_settle_seconds) {
      game_.Notify("Cannot restart: not in a quest");
      return;
    }

    const int quest_id = game_.CurrentQuestId();
    if (!game_.CanReplay(quest_id)) {
      game_.Notify("Cannot restart: quest was not recorded");
      return;
    }
    if (game_.IsQuestEnding()) {
      game_.Notify("Cannot restart: quest is ending");
      return;
    }
    if (!game_.SupportsMode(settings_.mode)) {
      game_.Notify("This RestartMode is not available");
      return;
    }
    if (settings_.mode == Mode::kViaHub && settings_.use_abandon &&
        !game_.CanAbandon()) {
      game_.Notify("Abandon a quest manually once first");
      return;
    }

    game_.Notify("Restarting quest");
    quest_id_ = quest_id;
    if (settings_.mode != Mode::kViaHub) {
      GoTo(Step::kDirectAccept, now);
      game_.CleanUp(settings_.mode);
      return;
    }

    GoTo(Step::kWaitForHub, now);
    if (settings_.use_abandon) {
      game_.Abandon();
    } else {
      game_.Return();
    }
  }

  void Stop(const char *reason) {
    step_ = Step::kIdle;
    game_.Notify(reason);
  }

  void GoTo(Step step, double now) {
    step_ = step;
    step_started_ = now;
    held_since_.reset();
  }

  bool InHub() { return game_.HasPlayer() && game_.IsHubStage(); }
  bool InField() { return game_.HasPlayer() && game_.IsQuestStage(); }
  bool InQuest() { return InField() && game_.CurrentQuestId() > 0; }

  bool HeldFor(double now, bool condition, double seconds) {
    if (!condition) {
      held_since_.reset();
      return false;
    }
    if (!held_since_) {
      held_since_ = now;
    }
    return now - *held_since_ >= seconds;
  }

  Game &game_;
  const Settings &settings_;
  Step step_ = Step::kIdle;
  int quest_id_ = -1;
  bool unloaded_ = false;
  std::optional<double> quest_since_;
  double step_started_ = 0;
  std::optional<double> held_since_;
};
} // namespace quest
