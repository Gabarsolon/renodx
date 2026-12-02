/* SPDX-License-Identifier: MIT */
#pragma once

#include <cstddef>
#include <cstdint>

namespace re3_hdr {

// Increment when ShaderInjectData changes, including same-sized layout changes.
constexpr std::uint32_t CORE_VERSION = 1u;

struct Shader {
  std::uint32_t hash;
  const std::uint8_t* code;
  std::size_t size;
};

// Borrowed only while the payload DLL is loaded. The host copies every byte.
struct Core {
  std::uint32_t version;
  std::uint32_t size;
  std::uint32_t injection_size;
  const Shader* shaders;
  std::size_t shader_count;
};

using GetCore = const Core* (*)(std::uint32_t version, std::uint32_t size);

}  // namespace re3_hdr
