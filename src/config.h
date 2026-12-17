#pragma once
// ini configure file

#include <cstdint>
#include <optional>

#include "common.h"
#include "hotkey.h"
#include "restarter.h"

namespace config {
extern quest::Settings settings;
extern hotkey::Chord keyboard_chord;
extern hotkey::Chord controller_chord;

void Load(HMODULE module);

void LoadSettings();

std::optional<uint32_t> LoadAbandonArgument();
void SaveAbandonArgument(uint32_t value);
} // namespace config
