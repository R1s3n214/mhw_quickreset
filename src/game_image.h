#pragma once
// .text and .data

#include <cstdint>
#include <span>
#include <vector>

struct Image {
  std::span<const uint8_t> all;
  std::vector<std::span<const uint8_t>> code;
  std::vector<std::span<const uint8_t>> data;
};

Image GetGameImage();
