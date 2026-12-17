#pragma once

#include <cstdint>
#include <cstring>
#include <span>
#include <string_view>
#include <vector>

namespace scan {
struct Pattern {
  std::vector<uint8_t> bytes;
  std::vector<bool> fixed; // false -> wildcard "?"
};

inline Pattern ParsePattern(std::string_view text) {
  auto hex = [](char c) -> int {
    if (c >= '0' && c <= '9') {
      return c - '0';
    }
    if (c >= 'a' && c <= 'f') {
      return c - 'a' + 10;
    }
    return c - 'A' + 10;
  };
  Pattern p;
  for (size_t i = 0; i < text.size();) {
    if (text[i] == ' ') {
      ++i;
    } else if (text[i] == '?') {
      p.bytes.push_back(0);
      p.fixed.push_back(false);
      while (i < text.size() && text[i] == '?') {
        ++i;
      }
    } else {
      p.bytes.push_back(
        static_cast<uint8_t>(hex(text[i]) << 4 | hex(text[i + 1])));
      p.fixed.push_back(true);
      i += 2;
    }
  }
  return p;
}

// Return position first matched, or nullptr.
// Wildcard is not allowed to be the first byte of Pattern.
inline const uint8_t *Find(std::span<const uint8_t> area, const Pattern &p) {
  const size_t n = p.bytes.size();
  if (n == 0 || area.size() < n) {
    return nullptr;
  }

  const uint8_t *cur = area.data();
  const uint8_t *last = area.data() + (area.size() - n);
  while (cur <= last) {
    cur = static_cast<const uint8_t *>(
      std::memchr(cur, p.bytes[0], last - cur + 1)
    );
    if (!cur) {
      return nullptr;
    }
    size_t i = 1;
    while (i < n && (!p.fixed[i] || cur[i] == p.bytes[i])) {
      ++i;
    }
    if (i == n) {
      return cur;
    }
    ++cur;
  }
  return nullptr;
}

template<typename SafeRead>
uintptr_t FindObjectByTypeName(std::span<const uint8_t> image,
                               std::span<const uint8_t> data,
                               std::string_view name, SafeRead read) {
  const auto begin = reinterpret_cast<uintptr_t>(image.data());
  const auto end = begin + image.size();
  auto in_image = [&](uintptr_t address, size_t size) {
    return address >= begin && address < end && end - address >= size;
  };
  auto load = [](uintptr_t address) {
    uintptr_t value;
    std::memcpy(&value, reinterpret_cast<const void *>(address), sizeof(value));
    return value;
  };

  for (size_t i = 0; i + 8 <= data.size(); i += 8) {
    const uintptr_t object = load(reinterpret_cast<uintptr_t>(data.data()) + i);
    if (object < 0x10000 || object >= 0x7FFFFFFF0000 || object % 8 != 0) {
      continue;
    }

    uintptr_t vtable;
    if (in_image(object, 8)) {
      vtable = load(object);
    } else if (!read(object, vtable)) {
      continue;
    }
    if (vtable % 8 != 0 || !in_image(vtable, 0x28)) {
      continue;
    }

    const uintptr_t get_dti = load(vtable + 0x20);
    if (!in_image(get_dti, 8)) {
      continue;
    }
    const auto *code = reinterpret_cast<const uint8_t *>(get_dti);
    if (code[0] != 0x48 || code[1] != 0x8D || code[2] != 0x05 ||
        code[7] != 0xC3) {
      continue;
    }

    int32_t displacement;
    std::memcpy(&displacement, code + 3, sizeof(displacement));
    const uintptr_t dti = get_dti + 7 + static_cast<intptr_t>(displacement);
    if (!in_image(dti, 16)) {
      continue;
    }

    const uintptr_t type_name = load(dti + 8);
    if (!in_image(type_name, name.size() + 1)) {
      continue;
    }
    const auto *chars = reinterpret_cast<const char *>(type_name);
    if (std::memcmp(chars, name.data(), name.size()) == 0 &&
        chars[name.size()] == '\0') {
      return object;
    }
  }
  return 0;
}
} // namespace scan
