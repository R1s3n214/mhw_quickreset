#pragma once

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <cstddef>
#include <cstdint>

#include "loader/loader.h"

inline constexpr auto kLogPrefix = "QuickReset: ";

template<class T>
T Read(const void *base, size_t offset) {
  return *reinterpret_cast<const T *>(static_cast<const char *>(base) + offset);
}
