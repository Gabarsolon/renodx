/* SPDX-License-Identifier: MIT */
#include "./shader_payload.hpp"

extern "C" __declspec(dllexport) const re3_hdr::Core* RE3HDRGetCore(std::uint32_t version, std::uint32_t size) {
  if (version != re3_hdr::CORE.version || size != re3_hdr::CORE.size) return nullptr;
  return &re3_hdr::CORE;
}
