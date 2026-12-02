/*
 * Copyright (C) 2026 RenoDX contributors
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#include <d3d11.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <list>
#include <mutex>
#include <optional>
#include <shared_mutex>
#include <span>
#include <string>
#include <vector>

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/resource.hpp"
#include "../../utils/resource_upgrade.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/shader.hpp"
#include "../../utils/swapchain.hpp"
#include "./core_logic.hpp"
#include "./shared.h"

namespace {

ShaderInjectData shader_injection = {.injection_magic = HUNTER_INJECTION_MAGIC};
float output_mode = 1.f;
float peak_white_nits = 1000.f;
float diffuse_white_nits = 203.f;
float graphics_white_nits = 203.f;
std::optional<reshade::api::color_space> current_color_space;

struct CoreState {
  std::shared_mutex gate;
  const thehunter_hdr::Core* active = thehunter_hdr::logic::GetCore();
#ifndef NDEBUG
  HMODULE module = nullptr;
  HMODULE loader = nullptr;
  std::vector<reshade::api::device*> devices;
  // Runtime replacements borrow spans. Retain every generation until shutdown,
  // including when a worker still references a previous pipeline revision.
  struct Replacement {
    std::uint32_t hash;
    std::vector<std::uint8_t> code;
  };
  std::list<std::vector<Replacement>> shaders;
#endif
};
CoreState core_state;

renodx::utils::resource::ResourceUpgradeInfo post_color_target = {
    .new_format = reshade::api::format::r16g16b16a16_float,
    .use_resource_view_cloning = true,
    .use_resource_view_hot_swap = true,
    .usage_set = static_cast<std::uint32_t>(reshade::api::resource_usage::shader_resource
                                            | reshade::api::resource_usage::render_target),
    .use_resource_view_cloning_and_upgrade = true,
    .name = thehunter_hdr::COLOR_TARGET_NAME,
};

bool PrepareColorTarget(reshade::api::device* device, reshade::api::resource_view target,
                        thehunter_hdr::ColorPredicate predicate) {
  if (target.handle == 0u) return false;
  const auto resource = device->get_resource_from_view(target);
  if (resource.handle == 0u) return false;

  // The creation-time rules missed the actual scene target. Identify color
  // by the verified draw instead, then use the same clone activation that
  // restored both brightness controls in the live DevKit test.
  std::optional<reshade::api::resource_desc> desc;
  renodx::utils::resource::GetResourceInfo(resource, [&](const auto& info) {
    if (!info.destroyed && !info.is_clone && !info.is_swap_chain) {
      desc = info.desc;
    }
  });
  // The core predicate runs outside the resource map lock. Its DLL lifetime is
  // protected by the outer core gate, not by a metadata callback.
  if (!desc.has_value() || !predicate(&*desc)) return false;
  bool eligible = false;
  renodx::utils::resource::UpdateResourceInfo(resource, [&](auto* info) {
    if (info->destroyed || info->is_clone || info->is_swap_chain) return;
    if (info->clone_target == nullptr) {
      info->clone_target = &post_color_target;
    }
    eligible = info->clone_target == &post_color_target;
  });
  return eligible;
}

void ActivatePostColorClones(reshade::api::command_list* cmd_list, thehunter_hdr::ColorPredicate predicate) {
  if (cmd_list->get_device()->get_api() != reshade::api::device_api::d3d11) return;
  auto* device = cmd_list->get_device();
  const auto targets = renodx::utils::swapchain::GetRenderTargets(cmd_list);
  bool activated = false;
  for (const auto target : targets) {
    if (PrepareColorTarget(device, target, predicate)) {
      activated |= renodx::mods::swapchain::ActivateCloneHotSwap(device, target);
    }
  }
  if (activated) {
    renodx::mods::swapchain::FlushDescriptors(cmd_list);
    renodx::mods::swapchain::RewriteRenderTargets(cmd_list, targets.size(), targets.data(), {0});
  }
}

bool OnToneMapDraw(reshade::api::command_list* cmd_list) {
  std::shared_lock lock(core_state.gate);
  core_state.active->tone_draw(cmd_list);
  return true;
}

bool OnPostProcessColorDraw(reshade::api::command_list* cmd_list) {
  std::shared_lock lock(core_state.gate);
  core_state.active->post_draw(cmd_list);
  return true;
}

renodx::mods::shader::CustomShaders custom_shaders = [] {
  renodx::mods::shader::CustomShaders shaders;
  const auto* core = thehunter_hdr::logic::GetCore();
  for (const auto& shader : std::span(core->shaders, core->shader_count)) {
    shaders.emplace(shader.hash, renodx::mods::shader::CustomShader{
                                     .crc32 = shader.hash,
                                     .code = std::span(shader.code, shader.size),
                                     .on_draw = OnToneMapDraw,
                                 });
  }
  for (const auto hash : {0x338BBD13u, 0x9470DB9Eu, 0x38B7C0ADu}) {
    shaders.emplace(hash, renodx::mods::shader::CustomShader{
                              .crc32 = hash,
                              .on_draw = OnPostProcessColorDraw,
                          });
  }
  return shaders;
}();

HRESULT PrepareNativeTarget(
    ID3D11RenderTargetView* original, ID3D11RenderTargetView** output, thehunter_hdr::ColorPredicate predicate) {
  if (original == nullptr || output == nullptr) return E_INVALIDARG;
  *output = nullptr;
  D3D11_RENDER_TARGET_VIEW_DESC desc;
  original->GetDesc(&desc);
  if (desc.Format == DXGI_FORMAT_R16G16B16A16_FLOAT) {
    original->AddRef();
    *output = original;
    return S_OK;
  }

  ID3D11Resource* native_resource = nullptr;
  original->GetResource(&native_resource);
  if (native_resource == nullptr) return E_FAIL;
  reshade::api::device* device = nullptr;
  renodx::utils::resource::GetResourceInfo(
      {reinterpret_cast<std::uint64_t>(native_resource)},
      [&](const renodx::utils::resource::ResourceInfo& info) { device = info.device; });
  native_resource->Release();
  if (device == nullptr) return E_FAIL;

  const reshade::api::resource_view view{reinterpret_cast<std::uint64_t>(original)};
  if (!PrepareColorTarget(device, view, predicate)) return E_FAIL;
  const auto clone = renodx::utils::resource::upgrade::GetResourceViewClone(view, {.activate = true});
  if (clone.handle == 0u) return E_FAIL;
  auto* cloned_view = reinterpret_cast<ID3D11RenderTargetView*>(clone.handle);
  cloned_view->AddRef();
  *output = cloned_view;
  return S_OK;
}

void SyncOutput() {
  std::shared_lock lock(core_state.gate);
  core_state.active->sync_output();
}

thehunter_hdr::Host MakeCoreHost() {
  return {
      .version = thehunter_hdr::CORE_VERSION,
      .size = sizeof(thehunter_hdr::Host),
      .injection = &shader_injection,
      .output_mode = &output_mode,
      .peak_white_nits = &peak_white_nits,
      .diffuse_white_nits = &diffuse_white_nits,
      .graphics_white_nits = &graphics_white_nits,
      .activate_colors = ActivatePostColorClones,
      .prepare_target = PrepareNativeTarget,
  };
}

#ifndef NDEBUG
void OnInitDevice(reshade::api::device* device) {
  if (device->get_api() != reshade::api::device_api::d3d11) return;
  std::unique_lock lock(core_state.gate);
  core_state.devices.push_back(device);
  if (!core_state.shaders.empty()) {
    for (const auto& shader : core_state.shaders.back()) {
      renodx::utils::shader::AddRuntimeReplacement(device, shader.hash, shader.code);
    }
  }
}

void OnDestroyDevice(reshade::api::device* device) {
  std::unique_lock lock(core_state.gate);
  std::erase(core_state.devices, device);
}

void OnPresentCore(reshade::api::command_queue*, reshade::api::swapchain*,
                   const reshade::api::rect*, const reshade::api::rect*,
                   std::uint32_t, const reshade::api::rect*) {
  // Only present performs file I/O or loads a DLL. Never load a library from
  // DllMain or ReShade's device-creation callback.
  static std::shared_mutex poll_gate;
  std::unique_lock poll_lock(poll_gate, std::try_to_lock);
  if (!poll_lock.owns_lock()) return;
  static auto last_poll = std::chrono::steady_clock::time_point::min();
  const auto now = std::chrono::steady_clock::now();
  if (last_poll != std::chrono::steady_clock::time_point::min()
      && now - last_poll < std::chrono::milliseconds(500)) return;
  last_poll = now;

  wchar_t module_path[32768] = {};
  if (GetModuleFileNameW(core_state.loader, module_path, 32768) == 0u) return;
  const auto folder = std::filesystem::path(module_path).parent_path();
  const auto source = folder / L"renodx-thehunter-core.dll";
  std::error_code error;
  const auto stamp = std::filesystem::last_write_time(source, error);
  if (error) return;  // A standalone loader retains its built-in core.
  const auto size = std::filesystem::file_size(source, error);
  if (error) return;
  static std::optional<std::filesystem::file_time_type> attempted_stamp;
  static std::uintmax_t attempted_size = 0;
  if (attempted_stamp == stamp && attempted_size == size) return;

  static std::uint64_t generation = 0;
  const auto shadow_dir = folder / L"renodx-thehunter-loaded";
  std::filesystem::create_directories(shadow_dir, error);
  if (error) return;
  const auto shadow = shadow_dir / (L"core_" + std::to_wstring(GetCurrentProcessId()) + L"_" + std::to_wstring(++generation) + L".dll");
  std::filesystem::copy_file(source, shadow, std::filesystem::copy_options::overwrite_existing, error);
  if (error) return;
  const auto copied_stamp = std::filesystem::last_write_time(source, error);
  if (error || copied_stamp != stamp) {
    std::filesystem::remove(shadow, error);
    return;
  }
  const auto copied_size = std::filesystem::file_size(source, error);
  if (error || copied_size != size) {
    std::filesystem::remove(shadow, error);
    return;
  }
  attempted_stamp = stamp;
  attempted_size = size;

  auto* candidate_module = LoadLibraryExW(shadow.c_str(), nullptr,
                                          LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
  const auto load_error = (candidate_module == nullptr ? GetLastError() : ERROR_SUCCESS);
  auto get_core = (candidate_module == nullptr ? nullptr
                                               : reinterpret_cast<thehunter_hdr::GetCore>(GetProcAddress(candidate_module, "HunterHDRGetCore")));
  const auto* candidate = (get_core == nullptr ? nullptr
                                               : get_core(thehunter_hdr::CORE_VERSION, sizeof(thehunter_hdr::Core)));
  bool accepted = candidate != nullptr && candidate->version == thehunter_hdr::CORE_VERSION
                  && candidate->size == sizeof(thehunter_hdr::Core)
                  && candidate->injection_size == sizeof(ShaderInjectData)
                  && candidate->start != nullptr && candidate->tone_draw != nullptr
                  && candidate->post_draw != nullptr && candidate->sync_output != nullptr
                  && candidate->get_state != nullptr && candidate->prepare_target != nullptr
                  && candidate->shaders != nullptr
                  && candidate->shader_count == thehunter_hdr::logic::GetCore()->shader_count;
  if (accepted) {
    std::vector<std::uint32_t> seen_hashes;
    const auto* builtin = thehunter_hdr::logic::GetCore();
    for (const auto& shader : std::span(candidate->shaders, candidate->shader_count)) {
      if (shader.code == nullptr || shader.size < 32u || shader.size > 4u * 1024u * 1024u
          || std::memcmp(shader.code, "DXBC", 4) != 0
          || std::ranges::find(seen_hashes, shader.hash) != seen_hashes.end()
          || std::ranges::none_of(std::span(builtin->shaders, builtin->shader_count), [&](const auto& expected) {
               return shader.hash == expected.hash;
             })) {
        accepted = false;
        break;
      }
      seen_hashes.push_back(shader.hash);
    }
  }

  HMODULE retired_module = nullptr;
  if (accepted) {
    std::unique_lock lock(core_state.gate);
    // Validate every variant before invalidating any working pipeline.
    for (auto* device : core_state.devices) {
      for (const auto& code : std::span(candidate->shaders, candidate->shader_count)) {
        ID3D11PixelShader* shader = nullptr;
        const auto result = reinterpret_cast<ID3D11Device*>(device->get_native())->CreatePixelShader(code.code, code.size, nullptr, &shader);
        if (shader != nullptr) {
          shader->Release();
        }
        if (FAILED(result)) {
          accepted = false;
          break;
        }
      }
      if (!accepted) break;
    }
    const auto host = MakeCoreHost();
    if (accepted) {
      accepted = candidate->start(&host);
    }
    if (accepted) {
      std::vector<CoreState::Replacement> replacements;
      replacements.reserve(candidate->shader_count);
      for (const auto& shader : std::span(candidate->shaders, candidate->shader_count)) {
        replacements.push_back({.hash = shader.hash, .code = {shader.code, shader.code + shader.size}});
      }
      core_state.shaders.push_back(std::move(replacements));
      for (auto* device : core_state.devices) {
        for (const auto& shader : core_state.shaders.back()) {
          renodx::utils::shader::AddRuntimeReplacement(device, shader.hash, shader.code);
        }
      }
      retired_module = core_state.module;
      core_state.module = candidate_module;
      core_state.active = candidate;
      core_state.active->sync_output();
    }
  }
  // Exclusive acquisition drained all old core calls. No callback or resource
  // stores a core address; shader spans above point into loader-owned copies.
  if (retired_module != nullptr) {
    FreeLibrary(retired_module);
  }
  if (!accepted && candidate_module != nullptr) {
    FreeLibrary(candidate_module);
  }
  std::ofstream log(folder / L"renodx-thehunter-loader.log", std::ios::app);
  log << (accepted ? "Loaded HDR core generation " : "Rejected HDR core generation ")
      << generation << " pid=" << GetCurrentProcessId() << " load_error=" << load_error << '\n';
  if (!accepted) {
    std::filesystem::remove(shadow, error);
  }
}

#endif

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool) {
  if (swapchain->get_device()->get_api() == reshade::api::device_api::d3d11) {
    current_color_space.reset();
  }
}

void OnPresent(reshade::api::command_queue*, reshade::api::swapchain* swapchain,
               const reshade::api::rect*, const reshade::api::rect*,
               std::uint32_t, const reshade::api::rect*) {
  if (swapchain == nullptr || swapchain->get_device()->get_api() != reshade::api::device_api::d3d11
      || !renodx::mods::swapchain::IsUpgraded(swapchain)) return;

  SyncOutput();
  const auto color_space = (output_mode != 0.f
                                ? reshade::api::color_space::hdr10_st2084
                                : reshade::api::color_space::srgb_nonlinear);
  if (current_color_space != color_space
      && renodx::utils::swapchain::ChangeColorSpace(swapchain, color_space)) {
    current_color_space = color_space;
  }
}

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "OutputMode",
        .binding = &output_mode,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "Output",
        .section = "Display",
        .labels = {"SDR", "HDR10"},
        .on_change_value = [](float, float) { SyncOutput(); },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &peak_white_nits,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Brightness",
        .tooltip = "Display peak brightness in nits.",
        .min = 80.f,
        .max = 4000.f,
        .on_change_value = [](float, float) { SyncOutput(); },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &diffuse_white_nits,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Brightness",
        .tooltip = "Scene reference white in nits. Does not scale the HUD.",
        .min = 48.f,
        .max = 500.f,
        .on_change_value = [](float, float) { SyncOutput(); },
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &graphics_white_nits,
        .default_value = 203.f,
        .label = "UI Brightness",
        .section = "Brightness",
        .tooltip = "HUD and menu reference white in nits.",
        .min = 48.f,
        .max = 500.f,
        .on_change_value = [](float, float) { SyncOutput(); },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
        .min = 0.25f,
        .max = 4.f,
        .format = "%.2f",
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeStrength",
        .binding = &shader_injection.color_grade_strength,
        .default_value = 100.f,
        .label = "Original Color Grading",
        .section = "Color Grading",
        .max = 100.f,
        .parse = [](float value) { return value * 0.01f; },
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSettings({
      {"OutputMode", 0.f},
      {"ColorGradeExposure", 1.f},
      {"ColorGradeStrength", 100.f},
  });
  SyncOutput();
}

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX for theHunter: Call of the Wild";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "HDR10 output with independent game and UI brightness.";

// Version 1 C ABI for the separate DLSS add-on. Bit 0 enables HDR, bit 1
// identifies extended-sRGB post color. Only values and COM references cross DLLs.
extern "C" __declspec(dllexport) std::uint32_t WINAPI HunterHDRGetState() {
  std::shared_lock lock(core_state.gate);
  return core_state.active->get_state();
}

extern "C" __declspec(dllexport) HRESULT WINAPI HunterHDRPrepareTarget(
    ID3D11RenderTargetView* original, ID3D11RenderTargetView** output) {
  std::shared_lock lock(core_state.gate);
  return core_state.active->prepare_target(original, output);
}

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;
#ifndef NDEBUG
      core_state.loader = h_module;
#endif
      {
        const auto host = MakeCoreHost();
        if (!core_state.active->start(&host)) return FALSE;
      }

      renodx::mods::shader::on_create_pipeline_layout = [](reshade::api::device* device, auto) {
        return device->get_api() == reshade::api::device_api::d3d11;
      };
      renodx::mods::shader::on_init_pipeline_layout = [](reshade::api::device* device, auto, auto) {
        return device->get_api() == reshade::api::device_api::d3d11;
      };
      renodx::mods::shader::force_pipeline_cloning = true;
      renodx::mods::shader::expected_constant_buffer_index = 13;
      renodx::mods::shader::expected_constant_buffer_space = 50;

      renodx::mods::swapchain::ignored_device_apis = {
          reshade::api::device_api::d3d9,
          reshade::api::device_api::d3d10,
          reshade::api::device_api::d3d12,
          reshade::api::device_api::opengl,
          reshade::api::device_api::vulkan,
      };
      renodx::mods::swapchain::expected_constant_buffer_index = 13;
      renodx::mods::swapchain::expected_constant_buffer_space = 50;
      renodx::mods::swapchain::use_resource_cloning = true;
      renodx::mods::swapchain::use_resource_cloning_dx12_only = false;
      renodx::mods::swapchain::use_auto_cloning = true;
      renodx::mods::swapchain::force_borderless = false;
      renodx::mods::swapchain::set_color_space = false;
      renodx::mods::swapchain::swapchain_proxy_compatibility_mode = false;
      renodx::mods::swapchain::swap_chain_proxy_shaders = {
          {reshade::api::device_api::d3d11,
           {.vertex_shader = __swap_chain_proxy_vertex_shader,
            .pixel_shader = __swap_chain_proxy_pixel_shader}},
      };
      renodx::mods::swapchain::SetUseHDR10(true);

      renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
      SyncOutput();
      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
#ifndef NDEBUG
      reshade::register_event<reshade::addon_event::present>(OnPresentCore);
#endif
      reshade::register_event<reshade::addon_event::present>(OnPresent);
      break;
    case DLL_PROCESS_DETACH:
#ifndef NDEBUG
      reshade::unregister_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::unregister_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
#endif
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
#ifndef NDEBUG
      reshade::unregister_event<reshade::addon_event::present>(OnPresentCore);
#endif
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
      break;
  }

  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);
#ifndef NDEBUG
  if (fdw_reason == DLL_PROCESS_ATTACH) {
    // Register after the shader module initializes per-device replacements.
    reshade::register_event<reshade::addon_event::init_device>(OnInitDevice);
    reshade::register_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
  }
#endif
  if (fdw_reason == DLL_PROCESS_DETACH) {
    reshade::unregister_addon(h_module);
  }
  return TRUE;
}
