/* SPDX-License-Identifier: MIT */

#include "./core_logic.hpp"

extern "C" __declspec(dllexport) const thehunter_hdr::Core* WINAPI HunterHDRGetCore(
    std::uint32_t version, std::uint32_t size) {
  if (version != thehunter_hdr::CORE_VERSION || size != sizeof(thehunter_hdr::Core)) return nullptr;
  return thehunter_hdr::logic::GetCore();
}
