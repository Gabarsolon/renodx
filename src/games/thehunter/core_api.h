#ifndef SRC_GAMES_THEHUNTER_CORE_API_H_
#define SRC_GAMES_THEHUNTER_CORE_API_H_

#include <d3d11.h>
#include <cstddef>
#include <cstdint>
#include <include/reshade.hpp>

#include "./shared.h"

namespace thehunter_hdr {

constexpr std::uint32_t CORE_VERSION = 2u;
constexpr char COLOR_TARGET_NAME[] = "theHunter verified post-tonemap color";
using ColorPredicate = bool (*)(const reshade::api::resource_desc*);

// Borrowed loader state. The loader owns settings, callbacks, clone targets and
// GPU resources; the core is called only while the loader's reload gate is held.
struct Host {
  std::uint32_t version;
  std::uint32_t size;
  ShaderInjectData* injection;
  float* output_mode;
  float* peak_white_nits;
  float* diffuse_white_nits;
  float* graphics_white_nits;
  void (*activate_colors)(reshade::api::command_list*, ColorPredicate);
  HRESULT (*prepare_target)(ID3D11RenderTargetView*, ID3D11RenderTargetView**, ColorPredicate);
};

struct Shader {
  std::uint32_t hash;
  const std::uint8_t* code;
  std::size_t size;
};

struct Core {
  std::uint32_t version;
  std::uint32_t size;
  std::size_t injection_size;
  bool (*start)(const Host*);
  void (*tone_draw)(reshade::api::command_list*);
  void (*post_draw)(reshade::api::command_list*);
  void (*sync_output)();
  std::uint32_t (*get_state)();
  HRESULT (*prepare_target)(ID3D11RenderTargetView*, ID3D11RenderTargetView**);
  const Shader* shaders;
  std::size_t shader_count;
};

using GetCore = const Core*(WINAPI*)(std::uint32_t, std::uint32_t);

}  // namespace thehunter_hdr

#endif  // SRC_GAMES_THEHUNTER_CORE_API_H_
