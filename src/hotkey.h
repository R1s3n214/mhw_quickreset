#pragma once

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace hotkey {
struct NamedCode {
  std::string_view name;
  uint32_t code;
};

// Windows key code
inline constexpr NamedCode kKeys[] = {
  {"ctrl", 0x11}, {"lctrl", 0xA2}, {"rctrl", 0xA3}, {"shift", 0x10},
  {"lshift", 0xA0}, {"rshift", 0xA1}, {"alt", 0x12}, {"lalt", 0xA4},
  {"ralt", 0xA5}, {"tab", 0x09}, {"space", 0x20}, {"backspace", 0x08},
  {"insert", 0x2D}, {"delete", 0x2E}, {"home", 0x24}, {"end", 0x23},
  {"pageup", 0x21}, {"pagedown", 0x22},
};

// sMhSteamController key code
inline constexpr NamedCode kButtons[] = {
  {"share", 1u << 0}, {"l3", 1u << 1}, {"r3", 1u << 2},
  {"options", 1u << 3}, {"up", 1u << 4}, {"right", 1u << 5},
  {"down", 1u << 6}, {"left", 1u << 7}, {"l1", 1u << 8},
  {"r1", 1u << 9}, {"l2", 1u << 10}, {"r2", 1u << 11},
  {"triangle", 1u << 12}, {"circle", 1u << 13}, {"cross", 1u << 14},
  {"square", 1u << 15},
};

inline std::optional<uint32_t> KeyCode(std::string_view name) {
  for (const auto &key: kKeys) {
    if (key.name == name) {
      return key.code;
    }
  }
  if (name.size() == 1 && std::isalnum(static_cast<unsigned char>(name[0]))) {
    return static_cast<uint32_t>(
      std::toupper(static_cast<unsigned char>(name[0])));
  }
  if (name.size() >= 2 && name.size() <= 3 && name[0] == 'f' &&
      std::all_of(name.begin() + 1, name.end(),
                  [](unsigned char c) { return std::isdigit(c); })) {
    const int number = std::stoi(std::string(name.substr(1)));
    if (number >= 1 && number <= 24) {
      return 0x70u + number - 1;
    }
  }
  return std::nullopt;
}

inline std::optional<uint32_t> ButtonCode(std::string_view name) {
  for (const auto &button: kButtons) {
    if (button.name == name) {
      return button.code;
    }
  }
  return std::nullopt;
}

template<typename Lookup>
std::vector<uint32_t> Parse(std::string_view text, Lookup lookup) {
  std::vector<uint32_t> codes;
  std::string name;
  for (size_t i = 0; i <= text.size(); ++i) {
    if (i < text.size() && text[i] != '+') {
      if (!std::isspace(static_cast<unsigned char>(text[i]))) {
        name += static_cast<char>(
          std::tolower(static_cast<unsigned char>(text[i])));
      }
      continue;
    }
    const auto code = lookup(name);
    if (!code) {
      return {};
    }
    codes.push_back(*code);
    name.clear();
  }
  return codes;
}

class Chord {
public:
  Chord() = default;

  explicit Chord(std::vector<uint32_t> codes): codes_(std::move(codes)) {
  }

  bool empty() const { return codes_.empty(); }

  template<typename IsDown>
  bool Update(IsDown is_down) {
    if (codes_.empty()) {
      return false;
    }
    const bool down = is_down(codes_.back());
    const bool pressed = down && !was_down_;
    was_down_ = down;
    return pressed && std::all_of(codes_.begin(), codes_.end() - 1, is_down);
  }

private:
  std::vector<uint32_t> codes_;
  bool was_down_ = false;
};
} // namespace hotkey
