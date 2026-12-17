#include <cstdio>
#include <string>
#include <vector>

#include "hotkey.h"
#include "memory_scan.h"
#include "restarter.h"

static int failures = 0;
#define CHECK(expr)                                          \
  do {                                                       \
    if (!(expr)) {                                           \
      ++failures;                                            \
      std::printf("%s:%d: %s\n", __FILE__, __LINE__, #expr); \
    }                                                        \
  } while (0)

using Step = quest::Restarter::Step;

struct FakeGame : quest::Game {
  int quest_id = -1;
  bool player = true, hub = true, room = false, ending = false,
    replayable = true, abandonable = false, supported = true;
  std::vector<std::string> calls;
  std::string message, log;

  int CurrentQuestId() override { return quest_id; }
  bool HasPlayer() override { return player; }
  bool IsHubStage() override { return hub; }
  bool IsQuestStage() override { return !hub && !room; }
  bool IsQuestEnding() override { return ending; }
  bool CanReplay(int) override { return replayable; }
  bool CanAbandon() override { return abandonable; }
  bool SupportsMode(quest::Mode) override { return supported; }

  void SkipQuestEnding() override {
    calls.push_back("skip");
    ending = false;
  }

  void CleanUp(quest::Mode) override { calls.push_back("cleanup"); }
  void Return() override { calls.push_back("return"); }
  void Abandon() override { calls.push_back("abandon"); }

  void Accept(int id) override {
    calls.push_back("accept " + std::to_string(id));
    quest_id = id;
  }

  void Depart() override { calls.push_back("depart"); }
  void Notify(const char *text) override { message = text; }
  void Log(const char *text) override { log = text; }
};

struct Scenario {
  FakeGame game;
  quest::Settings settings;
  quest::Restarter restarter{game, settings};

  void EnterQuest(int id, double now = -10) {
    game.quest_id = id;
    game.hub = false;
    restarter.OnUpdate(now);
  }

  void ArriveInHub() {
    game.quest_id = -1;
    game.hub = true;
  }
};

using Calls = std::vector<std::string>;

static void TestFullRestartTwice() {
  Scenario s;
  s.EnterQuest(101);
  for (double t: {0.0, 100.0}) {
    s.game.calls.clear();
    s.restarter.OnHotkey(t);
    CHECK(s.game.calls == Calls{"return"});
    s.restarter.OnUpdate(t + 1); // 仍在任务中
    s.ArriveInHub();
    s.game.player = false; // 加载中
    s.restarter.OnUpdate(t + 10);
    s.restarter.OnUpdate(t + 20);
    CHECK(s.game.calls.size() == 1);
    s.game.player = true;
    s.restarter.OnUpdate(t + 21);
    s.restarter.OnUpdate(t + 23.9);
    CHECK(s.game.calls.size() == 1);
    s.restarter.OnUpdate(t + 24);
    CHECK((s.game.calls == Calls{"return", "accept 101"}));
    s.restarter.OnUpdate(t + 25);
    s.restarter.OnUpdate(t + 26.9);
    CHECK(s.game.calls.size() == 2);
    s.restarter.OnUpdate(t + 27);
    s.restarter.OnUpdate(t + 28); // 不能重复出发
    CHECK((s.game.calls == Calls{"return", "accept 101", "depart"}));
    s.EnterQuest(101, t + 40);
    CHECK(s.restarter.step() == Step::kIdle);
  }
}

static void TestSettleTimerResetsWhenConditionBreaks() {
  Scenario s;
  s.EnterQuest(1);
  s.restarter.OnHotkey(0);
  s.ArriveInHub();
  s.restarter.OnUpdate(1);
  s.game.player = false;
  s.restarter.OnUpdate(3);
  s.game.player = true;
  s.restarter.OnUpdate(5);
  s.restarter.OnUpdate(7);
  CHECK(s.game.calls == Calls{"return"});
  s.restarter.OnUpdate(8);
  CHECK(s.game.calls.size() == 2);
}

static void TestRefusals() {
  Scenario hub;
  hub.restarter.OnHotkey(0);
  CHECK(hub.game.calls.empty());

  Scenario room; // 接了任务后回房间，不算在任务中
  room.game.room = true;
  room.EnterQuest(1);
  room.restarter.OnHotkey(0);
  CHECK(room.game.calls.empty());

  Scenario loading; // 刚进入任务时不允许重开
  loading.EnterQuest(1, 0);
  loading.restarter.OnHotkey(2);
  CHECK(loading.game.calls.empty());
  loading.restarter.OnHotkey(3);
  CHECK(loading.game.calls == Calls{"return"});

  Scenario settle; // 等待时间可以配置
  settle.settings.quest_settle_seconds = 1;
  settle.EnterQuest(1, 0);
  settle.restarter.OnHotkey(0.9);
  CHECK(settle.game.calls.empty());
  settle.restarter.OnHotkey(1);
  CHECK(settle.game.calls == Calls{"return"});

  Scenario unrecorded;
  unrecorded.game.replayable = false;
  unrecorded.EnterQuest(1);
  unrecorded.restarter.OnHotkey(0);
  CHECK(unrecorded.game.calls.empty());

  Scenario ending;
  ending.game.ending = true;
  ending.EnterQuest(1);
  ending.restarter.OnHotkey(0);
  CHECK(ending.game.calls.empty());

  Scenario abandon;
  abandon.settings.use_abandon = true;
  abandon.EnterQuest(1);
  abandon.restarter.OnHotkey(0);
  CHECK(abandon.game.calls.empty());
  abandon.game.abandonable = true;
  abandon.restarter.OnHotkey(1);
  CHECK(abandon.game.calls == Calls{"abandon"});
}

static void TestCancelAndTimeout() {
  Scenario s;
  s.EnterQuest(1);
  s.restarter.OnHotkey(0);
  s.restarter.OnHotkey(1);
  CHECK(s.restarter.step() == Step::kIdle);
  s.ArriveInHub();
  s.restarter.OnUpdate(50);
  s.restarter.OnUpdate(60);
  CHECK(s.game.calls == Calls{"return"});

  s.EnterQuest(1, 90);
  s.restarter.OnHotkey(100);
  s.restarter.OnUpdate(220);
  CHECK(s.restarter.step() == Step::kWaitForHub);
  s.restarter.OnUpdate(221);
  CHECK(s.restarter.step() == Step::kIdle);
  CHECK(s.game.log == "Quest restart timed out");
  CHECK(s.game.message == "Restarting quest"); // 超时只写日志，不弹窗
}

static void TestSkipsEndingOnlyWhileLeaving() {
  Scenario s;
  s.EnterQuest(1);
  s.restarter.OnHotkey(0);
  s.game.ending = true;
  s.restarter.OnUpdate(1);
  CHECK((s.game.calls == Calls{"return", "skip"}));

  Scenario idle; // 没按热键时不能干预正常的任务结束
  idle.EnterQuest(1);
  idle.game.ending = true;
  idle.restarter.OnUpdate(1);
  CHECK(idle.game.calls.empty());
}

static void TestDirectRestart() {
  Scenario s;
  s.settings.mode = quest::Mode::kDirectLeave;
  s.EnterQuest(7);
  s.restarter.OnHotkey(0);
  CHECK(s.game.calls == Calls{"cleanup"});
  s.game.quest_id = -1;
  s.restarter.OnUpdate(0.1);
  s.restarter.OnUpdate(0.5);
  CHECK(s.game.calls.size() == 1);
  s.restarter.OnUpdate(0.6);
  CHECK((s.game.calls == Calls{"cleanup", "accept 7"}));
  s.restarter.OnUpdate(0.7);
  s.restarter.OnUpdate(1.2);
  CHECK((s.game.calls == Calls{"cleanup", "accept 7", "depart"}));
  s.restarter.OnUpdate(5); // 还没开始加载，不能当成已完成
  CHECK(s.restarter.step() == Step::kWaitForReload);
  s.game.player = false;
  s.restarter.OnUpdate(6);
  s.game.player = true;
  s.restarter.OnUpdate(20);
  CHECK(s.restarter.step() == Step::kIdle);
  CHECK(s.game.message == "Quest restarted");
}

static void TestDirectFallsBackToHub() {
  Scenario s;
  s.settings.mode = quest::Mode::kDirectLeave;
  s.EnterQuest(7);
  s.restarter.OnHotkey(0);
  s.game.player = false;
  s.restarter.OnUpdate(1);
  s.ArriveInHub();
  s.game.player = true;
  for (double t: {10.0, 11.0, 14.0, 15.0, 17.0}) {
    s.restarter.OnUpdate(t);
  }
  CHECK((s.game.calls == Calls{"cleanup", "accept 7", "depart"}));
  CHECK(s.restarter.step() == Step::kWaitForEnter);
}

static void TestUnsupportedMode() {
  Scenario s;
  s.settings.mode = quest::Mode::kDirectCancel;
  s.game.supported = false;
  s.EnterQuest(1);
  s.restarter.OnHotkey(0);
  CHECK(s.game.calls.empty());
}

static void TestPattern() {
  const std::vector<uint8_t> data{0x48, 0x48, 0x8B, 0x10, 0x20, 0xC3};
  CHECK(scan::Find(data, scan::ParsePattern("48 8b ? ?? C3")) ==
    data.data() + 1);
  CHECK(scan::Find(data, scan::ParsePattern("20 C3")) == data.data() + 4);
  CHECK(scan::Find(data, scan::ParsePattern("C3 00")) == nullptr);
}

static void TestFindObjectByTypeName() {
  alignas(8) static uint8_t image[0x400] = {};
  auto put = [](size_t at, auto value) {
    std::memcpy(image + at, &value, sizeof(value));
  };
  auto address = [](size_t at) {
    return reinterpret_cast<uintptr_t>(image + at);
  };
  auto make_type = [&](size_t at,
                       const char *name) {
    // 虚表、getDTI、DTI、名字
    put(at + 0x20, address(at + 0x30));
    const uint8_t lea[]{0x48, 0x8D, 0x05};
    std::memcpy(image + at + 0x30, lea, 3);
    put(at + 0x33, static_cast<int32_t>(0x40 - 0x37));
    image[at + 0x37] = 0xC3;
    put(at + 0x48, address(at + 0x60));
    std::strcpy(reinterpret_cast<char *>(image + at + 0x60), name);
  };
  make_type(0x100, "sPlayerExtra");
  make_type(0x200, "sPlayer");

  static uintptr_t other = address(0x100), player = address(0x200),
    plain = 0x1234;
  put(0x00, uintptr_t{0x7FFFFFFE0000}); // 读不到的地址
  put(0x08, reinterpret_cast<uintptr_t>(&plain));
  put(0x10, reinterpret_cast<uintptr_t>(&other));
  put(0x18, reinterpret_cast<uintptr_t>(&player));

  auto read = [](uintptr_t at, uintptr_t &value) {
    if (at == 0x7FFFFFFE0000) {
      return false;
    }
    std::memcpy(&value, reinterpret_cast<void *>(at), sizeof(value));
    return true;
  };
  const std::span<const uint8_t> all{image};
  CHECK(scan::FindObjectByTypeName(all, all.first(0x20), "sPlayer", read) ==
    reinterpret_cast<uintptr_t>(&player));
  CHECK(scan::FindObjectByTypeName(all, all.first(0x20), "sMhArea", read) == 0);
}

static void TestHotkey() {
  using Codes = std::vector<uint32_t>;
  CHECK((hotkey::Parse("LCtrl + F5", hotkey::KeyCode) == Codes{0xA2, 0x74}));
  CHECK((hotkey::Parse("shift+r", hotkey::KeyCode) == Codes{0x10, 'R'}));
  CHECK((hotkey::Parse("L3+R3", hotkey::ButtonCode) == Codes{2, 4}));
  for (const char *bad: {"", "Ctrl+", "Ctrl+F25", "Ctrl+Foo", "F"}) {
    CHECK(hotkey::Parse(bad, hotkey::KeyCode).empty() ==
    (std::string(bad) != "F"));
  }

  hotkey::Chord chord(Codes{1, 2});
  bool ctrl = false, key = false;
  auto down = [&](uint32_t code) { return code == 1 ? ctrl : key; };
  key = true;
  CHECK(!chord.Update(down));
  ctrl = true;
  CHECK(!chord.Update(down)); // 触发键必须后按
  key = false;
  CHECK(!chord.Update(down));
  key = true;
  CHECK(chord.Update(down));
  CHECK(!chord.Update(down)); // 按住不重复触发
}

int main() {
  TestFullRestartTwice();
  TestSettleTimerResetsWhenConditionBreaks();
  TestRefusals();
  TestCancelAndTimeout();
  TestSkipsEndingOnlyWhileLeaving();
  TestDirectRestart();
  TestDirectFallsBackToHub();
  TestUnsupportedMode();
  TestPattern();
  TestFindObjectByTypeName();
  TestHotkey();
  std::printf(failures ? "%d check(s) failed\n" : "all tests passed\n",
              failures);
  return failures != 0;
}
