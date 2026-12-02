/* SPDX-License-Identifier: MIT */
#pragma once

#include <iterator>

#include <embed/shaders.h>

#include "./core_api.h"
#include "./shared.h"

namespace re3_hdr {

#pragma push_macro("CustomShaderEntry")
#undef CustomShaderEntry
#define CustomShaderEntry(crc) {.hash = crc, .code = __##crc.data(), .size = __##crc.size()}
static constexpr Shader SHADERS[] = {__ALL_CUSTOM_SHADERS};
#pragma pop_macro("CustomShaderEntry")

static constexpr Core CORE = {
    .version = CORE_VERSION,
    .size = sizeof(Core),
    .injection_size = sizeof(ShaderInjectData),
    .shaders = SHADERS,
    .shader_count = std::size(SHADERS),
};

}  // namespace re3_hdr
