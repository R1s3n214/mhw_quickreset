#include "config.h"

#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>

using namespace loader;

namespace config {
quest::Settings settings;
hotkey::Chord keyboard_chord;
hotkey::Chord controller_chord;

namespace {
constexpr auto kDefaultHotkey = "LCtrl+F5";
constexpr auto kSection = L"QuickReset";

std::wstring config_path;

std::string ReadConfig(const wchar_t *key, const wchar_t *fallback) {
  wchar_t buffer[128];
  GetPrivateProfileStringW(kSection, key, fallback, buffer, 128, config_path.c_str());
  std::string text;
  for (const wchar_t *c = buffer; *c; ++c) {
    text += *c < 0x80 ? static_cast<char>(*c) : '?';
  }
  return text;
}

double ReadSeconds(const wchar_t *key, double fallback) {
  const auto text = ReadConfig(key, L"");
  char *end = nullptr;
  const double value = std::strtod(text.c_str(), &end);
  return end != text.c_str() && value >= 0 ? value : fallback;
}
} // namespace

void LoadSettings() {
  const quest::Settings defaults;
  const auto mode = ReadConfig(L"RestartMode", L"0");
  settings.mode = mode.size() == 1 && mode[0] >= '0' && mode[0] <= '3'
                    ? static_cast<quest::Mode>(mode[0] - '0')
                    : defaults.mode;
  settings.use_abandon = ReadConfig(L"UseAbandon", L"0") == "1";
  settings.quest_settle_seconds = ReadSeconds(L"QuestSettleSeconds", defaults.quest_settle_seconds);
  settings.hub_settle_seconds = ReadSeconds(L"HubSettleSeconds", defaults.hub_settle_seconds);
  settings.depart_delay_seconds = ReadSeconds(L"DepartDelaySeconds", defaults.depart_delay_seconds);
  settings.step_timeout_seconds = ReadSeconds(L"StepTimeoutSeconds", defaults.step_timeout_seconds);
  settings.direct_delay_seconds = ReadSeconds(L"DirectDelaySeconds", defaults.direct_delay_seconds);
}

void Load(HMODULE module) {
  wchar_t path[MAX_PATH];
  GetModuleFileNameW(module, path, MAX_PATH);
  config_path = path;
  config_path.replace(config_path.find_last_of(L'.'), std::wstring::npos, L".ini");

  if (GetFileAttributesW(config_path.c_str()) == INVALID_FILE_ATTRIBUTES) {
    std::ofstream(std::filesystem::path(config_path))
      << "[QuickReset]\n"
      << "Hotkey=" << kDefaultHotkey << "\n"
      << "ControllerHotkey=\n"
      << "RestartMode=0\n"
      << "UseAbandon=0\n"
      << "QuestSettleSeconds=1\n"
      << "HubSettleSeconds=3\n"
      << "DepartDelaySeconds=2\n"
      << "StepTimeoutSeconds=120\n"
      << "DirectDelaySeconds=0.5\n";
  }

  const auto key_text = ReadConfig(L"Hotkey", L"LCtrl+F5");
  auto keys = hotkey::Parse(key_text, hotkey::KeyCode);
  if (keys.empty()) {
    LOG(ERR) << kLogPrefix << "invalid Hotkey \"" << key_text << "\", using " << kDefaultHotkey;
    keys = hotkey::Parse(kDefaultHotkey, hotkey::KeyCode);
  }
  keyboard_chord = hotkey::Chord(keys);

  const auto button_text = ReadConfig(L"ControllerHotkey", L"");
  const auto buttons = hotkey::Parse(button_text, hotkey::ButtonCode);
  if (buttons.empty() && !button_text.empty()) {
    LOG(ERR) << kLogPrefix << "invalid ControllerHotkey \"" << button_text << "\"";
  }
  controller_chord = hotkey::Chord(buttons);

  LoadSettings();
}

std::optional<uint32_t> LoadAbandonArgument() {
  const auto text = ReadConfig(L"AbandonArgument", L"");
  if (text.empty()) {
    return std::nullopt;
  }
  return static_cast<uint32_t>(std::strtoul(text.c_str(), nullptr, 10));
}

void SaveAbandonArgument(uint32_t value) {
  WritePrivateProfileStringW(kSection, L"AbandonArgument", std::to_wstring(value).c_str(),
                             config_path.c_str());
}
} // namespace config
