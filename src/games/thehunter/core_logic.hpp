#pragma once

#include <algorithm>
#include <mutex>
#include <shared_mutex>
#include <vector>

#include <embed/shaders.h>

#include "../../utils/resource.hpp"
#include "./core_api.h"

namespace thehunter_hdr::logic {

static Host host;

struct ColorPhase {
  std::shared_mutex gate;
  struct Target {
    reshade::api::resource resource;
    renodx::utils::resource::ResourceUpgradeInfo* owner;
  };
  std::vector<Target> targets;
  bool registered = false;

  ~ColorPhase() {
    // This consumer has no events or resource callbacks. The permanent loader
    // remains the event owner; balance metadata access before unloading a core.
    if (registered) {
      renodx::utils::resource::shared.UnregisterModule();
    }
  }
};
static ColorPhase color_phase;

static void TrackColorTarget(ID3D11RenderTargetView* target) {
  if (target == nullptr) return;
  ColorPhase::Target tracked{};
  renodx::utils::resource::GetResourceViewInfo(
      {reinterpret_cast<std::uint64_t>(target)}, [&](const auto& info) {
        if (info.destroyed || info.is_swap_chain || info.clone_target == nullptr
            || info.clone_target->name != COLOR_TARGET_NAME) return;
        tracked = {.resource = info.original_resource, .owner = info.clone_target};
      });
  if (tracked.resource.handle == 0u) return;
  std::unique_lock lock(color_phase.gate);
  if (std::ranges::none_of(color_phase.targets, [&](const auto& item) {
        return item.resource.handle == tracked.resource.handle && item.owner == tracked.owner;
      })) {
    color_phase.targets.push_back(tracked);
  }
}

static void EndColorPhase() {
  std::unique_lock lock(color_phase.gate);
  std::erase_if(color_phase.targets, [](const auto& target) {
    std::vector<std::uint64_t> views;
    bool live = false;
    renodx::utils::resource::UpdateResourceInfo(target.resource, [&](auto* info) {
      if (info->destroyed || info->is_clone || info->is_swap_chain || info->clone_target != target.owner) return;
      live = true;
      if (!info->clone_enabled || !info->clone_can_deactivate) return;
      info->clone_enabled = false;
      info->clone_can_deactivate = false;
      views.assign(info->resource_view_handles.begin(), info->resource_view_handles.end());
    });
    // This is the metadata transition used by DeactivateCloneHotSwap. Collect
    // view handles first; never acquire a second metadata-map lock in a callback.
    for (const auto view : views) {
      renodx::utils::resource::UpdateResourceViewInfo({view}, [&](auto* info) {
        if (info->destroyed || info->is_clone || info->clone_target != target.owner) return;
        info->clone_enabled = false;
        info->clone_can_deactivate = false;
      });
    }
    return !live;
  });
}

static bool IsColorTarget(const reshade::api::resource_desc* desc) {
  return desc->type == reshade::api::resource_type::texture_2d
         && desc->texture.samples == 1u && desc->texture.depth_or_layers == 1u
         && desc->texture.levels == 1u && desc->texture.width > 0u && desc->texture.height > 0u
         && (desc->texture.format == reshade::api::format::r8g8b8a8_typeless
             || desc->texture.format == reshade::api::format::r8g8b8a8_unorm);
}

static bool Start(const Host* next) {
  if (next == nullptr || next->version != CORE_VERSION || next->size != sizeof(Host)
      || next->injection == nullptr || next->output_mode == nullptr
      || next->peak_white_nits == nullptr || next->diffuse_white_nits == nullptr
      || next->graphics_white_nits == nullptr || next->activate_colors == nullptr
      || next->prepare_target == nullptr) return false;
  host = *next;
  if (!color_phase.registered) {
    renodx::utils::resource::shared.RegisterModule();
    color_phase.registered = renodx::utils::resource::shared.data != nullptr;
    if (!color_phase.registered) return false;
    // A replacement core also retires clones left active by an older core.
    renodx::utils::resource::ForEachResourceInfo([](const auto& info) {
      if (!info.destroyed && !info.is_clone && !info.is_swap_chain && info.clone_target != nullptr
          && info.clone_target->name == COLOR_TARGET_NAME) {
        color_phase.targets.push_back({.resource = info.resource, .owner = info.clone_target});
      }
    });
  }
  EndColorPhase();
  return true;
}

static void ToneDraw(reshade::api::command_list* cmd_list) {
  host.injection->has_float_target = 0.f;
  // SDR comparison keeps the game's original scene formats. EndColorPhase
  // retires any HDR clones at presentation before the following SDR frame.
  if (*host.output_mode == 0.f) return;
  if (cmd_list->get_device()->get_api() != reshade::api::device_api::d3d11) return;
  host.activate_colors(cmd_list, IsColorTarget);
  ID3D11RenderTargetView* target = nullptr;
  reinterpret_cast<ID3D11DeviceContext*>(cmd_list->get_native())->OMGetRenderTargets(1, &target, nullptr);
  if (target != nullptr) {
    D3D11_RENDER_TARGET_VIEW_DESC desc;
    target->GetDesc(&desc);
    host.injection->has_float_target = (desc.Format == DXGI_FORMAT_R16G16B16A16_FLOAT ? 1.f : 0.f);
    TrackColorTarget(target);
    target->Release();
  }
}

static void PostDraw(reshade::api::command_list* cmd_list) {
  if (cmd_list == nullptr || *host.output_mode == 0.f) return;
  host.activate_colors(cmd_list, IsColorTarget);
  if (cmd_list->get_device()->get_api() != reshade::api::device_api::d3d11) return;
  ID3D11RenderTargetView* target = nullptr;
  reinterpret_cast<ID3D11DeviceContext*>(cmd_list->get_native())->OMGetRenderTargets(1, &target, nullptr);
  if (target != nullptr) {
    TrackColorTarget(target);
    target->Release();
  }
}

static void SyncOutput() {
  // The scene and motion-blur textures alias G-buffer MRTs next frame. Their
  // packed geometry channels must use original RGBA8 views until tone mapping.
  EndColorPhase();
  const bool hdr_enabled = *host.output_mode != 0.f;
  host.injection->peak_white_nits = (hdr_enabled ? *host.peak_white_nits : 1.f);
  host.injection->diffuse_white_nits = (hdr_enabled ? *host.diffuse_white_nits : 1.f);
  host.injection->graphics_white_nits = (hdr_enabled ? *host.graphics_white_nits : 1.f);
  host.injection->swap_chain_output_preset = (hdr_enabled ? HUNTER_OUTPUT_HDR10 : HUNTER_OUTPUT_SDR);
}

static std::uint32_t GetState() {
  return 0x00010002u | (*host.output_mode != 0.f ? 1u : 0u);
}

static HRESULT PrepareTarget(ID3D11RenderTargetView* original, ID3D11RenderTargetView** output) {
  const auto result = host.prepare_target(original, output, IsColorTarget);
  if (SUCCEEDED(result) && output != nullptr) {
    TrackColorTarget(*output);
  }
  return result;
}

inline const Core* GetCore() {
#pragma push_macro("CustomShaderEntry")
#undef CustomShaderEntry
#define CustomShaderEntry(crc) {.hash = crc, .code = __##crc.data(), .size = __##crc.size()}
  static const Shader shaders[] = {__ALL_CUSTOM_SHADERS};
#pragma pop_macro("CustomShaderEntry")
  static const Core api{
      .version = CORE_VERSION,
      .size = sizeof(Core),
      .injection_size = sizeof(ShaderInjectData),
      .start = Start,
      .tone_draw = ToneDraw,
      .post_draw = PostDraw,
      .sync_output = SyncOutput,
      .get_state = GetState,
      .prepare_target = PrepareTarget,
      .shaders = shaders,
      .shader_count = sizeof(shaders) / sizeof(shaders[0]),
  };
  return &api;
}

}  // namespace thehunter_hdr::logic
