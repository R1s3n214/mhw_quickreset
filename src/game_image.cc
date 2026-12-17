#include "game_image.h"

#include "common.h"

Image GetGameImage() {
  const auto *base = reinterpret_cast<const uint8_t *>(GetModuleHandleW(nullptr));
  const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
  const auto *nt = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(base + dos->e_lfanew);

  Image image;
  image.all = {base, nt->OptionalHeader.SizeOfImage};
  const auto *section = IMAGE_FIRST_SECTION(nt);
  for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
    const std::span<const uint8_t> area{base + section->VirtualAddress, section->Misc.VirtualSize};
    if (section->Characteristics & IMAGE_SCN_MEM_EXECUTE) {
      image.code.push_back(area);
    } else if (section->Characteristics & IMAGE_SCN_MEM_WRITE) {
      image.data.push_back(area);
    }
  }
  return image;
}
