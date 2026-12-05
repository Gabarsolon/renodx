/*
 * Based on src/games/generic, Copyright (C) 2024 Carlos Lopez
 * SPDX-License-Identifier: MIT
 */

#define ImTextureID ImU64

#define DEBUG_LEVEL_0

#include <deps/imgui/imgui.h>
#include <include/reshade.hpp>

#include <embed/shaders.h>

#include "../../mods/shader.hpp"
#include "../../mods/swapchain.hpp"
#include "../../utils/date.hpp"
#include "../../utils/settings.hpp"
#include "../../utils/swapchain.hpp"
#include "./shared.h"

namespace {

// tonemap/ holds the grading pass permutations that PQ-encode the scene for the 33^3 LUT
// (generated locally by tools/gen_tonemap.py).
renodx::mods::shader::CustomShaders custom_shaders = {__ALL_CUSTOM_SHADERS};

ShaderInjectData shader_injection;

bool IsHdrToneMapped() {
  return shader_injection.tone_map_type > 1.f;
}

renodx::utils::settings::Settings settings = {
    new renodx::utils::settings::Setting{
        .key = "ToneMapType",
        .binding = &shader_injection.tone_map_type,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 3.f,
        .label = "Tone Mapper",
        .section = "Tone Mapping",
        .tooltip = "Vanilla shows the game's SDR picture. None skips the HDR roll-off (diagnostic).",
        .labels = {"Vanilla", "None", "ACES", "RenoDRT"},
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapPeakNits",
        .binding = &shader_injection.peak_white_nits,
        .default_value = 1000.f,
        .can_reset = false,
        .label = "Peak Brightness",
        .section = "Tone Mapping",
        .tooltip = "Peak brightness of your display, in nits.",
        .min = 80.f,
        .max = 4000.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapGameNits",
        .binding = &shader_injection.diffuse_white_nits,
        .default_value = 203.f,
        .label = "Game Brightness",
        .section = "Tone Mapping",
        .tooltip = "Nits of 100% white in the 3D scene.",
        .min = 48.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "ToneMapUINits",
        .binding = &shader_injection.graphics_white_nits,
        .default_value = 203.f,
        .label = "UI Brightness",
        .section = "Tone Mapping",
        .tooltip = "Nits of 100% white in menus and HUD.",
        .min = 48.f,
        .max = 500.f,
    },
    new renodx::utils::settings::Setting{
        .key = "GammaCorrection",
        .binding = &shader_injection.gamma_correction,
        .value_type = renodx::utils::settings::SettingValueType::INTEGER,
        .default_value = 1.f,
        .label = "SDR EOTF Emulation",
        .section = "Tone Mapping",
        .tooltip = "How the SDR monitor you compare with displays the game. Off is sRGB.",
        .labels = {"Off", "2.2", "BT.1886"},
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeExposure",
        .binding = &shader_injection.tone_map_exposure,
        .default_value = 1.f,
        .label = "Exposure",
        .section = "Color Grading",
        .max = 2.f,
        .format = "%.2f",
        .is_enabled = IsHdrToneMapped,
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlights",
        .binding = &shader_injection.tone_map_highlights,
        .default_value = 50.f,
        .label = "Highlights",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = IsHdrToneMapped,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeShadows",
        .binding = &shader_injection.tone_map_shadows,
        .default_value = 50.f,
        .label = "Shadows",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = IsHdrToneMapped,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeContrast",
        .binding = &shader_injection.tone_map_contrast,
        .default_value = 50.f,
        .label = "Contrast",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = IsHdrToneMapped,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeSaturation",
        .binding = &shader_injection.tone_map_saturation,
        .default_value = 50.f,
        .label = "Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = IsHdrToneMapped,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeHighlightSaturation",
        .binding = &shader_injection.tone_map_highlight_saturation,
        .default_value = 50.f,
        .label = "Highlight Saturation",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = IsHdrToneMapped,
        .parse = [](float value) { return value * 0.02f; },
    },
    new renodx::utils::settings::Setting{
        .key = "ColorGradeBlowout",
        .binding = &shader_injection.tone_map_blowout,
        .default_value = 0.f,
        .label = "Blowout",
        .section = "Color Grading",
        .max = 100.f,
        .is_enabled = IsHdrToneMapped,
        .parse = [](float value) { return value * 0.01f; },
    },
    new renodx::utils::settings::Setting{
        .value_type = renodx::utils::settings::SettingValueType::TEXT,
        .label = "Version: " + std::string(renodx::utils::date::ISO_DATE),
        .section = "About",
    },
};

void OnPresetOff() {
  renodx::utils::settings::UpdateSetting("ToneMapType", 0.f);
  renodx::utils::settings::UpdateSetting("ToneMapPeakNits", 203.f);
  renodx::utils::settings::UpdateSetting("ToneMapGameNits", 203.f);
  renodx::utils::settings::UpdateSetting("ToneMapUINits", 203.f);
  renodx::utils::settings::UpdateSetting("GammaCorrection", 1.f);
  renodx::utils::settings::UpdateSetting("ColorGradeExposure", 1.f);
  renodx::utils::settings::UpdateSetting("ColorGradeHighlights", 50.f);
  renodx::utils::settings::UpdateSetting("ColorGradeShadows", 50.f);
  renodx::utils::settings::UpdateSetting("ColorGradeContrast", 50.f);
  renodx::utils::settings::UpdateSetting("ColorGradeSaturation", 50.f);
  renodx::utils::settings::UpdateSetting("ColorGradeHighlightSaturation", 50.f);
  renodx::utils::settings::UpdateSetting("ColorGradeBlowout", 0.f);
}

bool fired_on_init_swapchain = false;

void OnInitSwapchain(reshade::api::swapchain* swapchain, bool resize) {
  if (fired_on_init_swapchain) return;
  fired_on_init_swapchain = true;
  auto peak = renodx::utils::swapchain::GetPeakNits(swapchain);
  if (!peak.has_value()) return;
  for (auto* setting : settings) {
    if (setting->key != "ToneMapPeakNits") continue;
    setting->default_value = peak.value();
    setting->can_reset = true;
    break;
  }
}

bool initialized = false;

}  // namespace

extern "C" __declspec(dllexport) constexpr const char* NAME = "RenoDX";
extern "C" __declspec(dllexport) constexpr const char* DESCRIPTION = "RenoDX for FIFA 17";

BOOL APIENTRY DllMain(HMODULE h_module, DWORD fdw_reason, LPVOID lpv_reserved) {
  switch (fdw_reason) {
    case DLL_PROCESS_ATTACH:
      if (!reshade::register_addon(h_module)) return FALSE;

      if (!initialized) {
        // Leave the game's own pipelines untouched and swap clones at draw time, so other add-ons
        // that identify shaders by bytecode hash still see the original code.
        renodx::mods::shader::force_pipeline_cloning = true;
        renodx::mods::shader::expected_constant_buffer_index = 13;

        renodx::mods::swapchain::expected_constant_buffer_index = 13;
        renodx::mods::swapchain::use_resource_cloning = true;
        // The proxy pass must always run: the game writes SDR gamma, the swapchain expects HDR.
        renodx::mods::swapchain::swapchain_proxy_compatibility_mode = false;
        renodx::mods::swapchain::swap_chain_proxy_vertex_shader = __swap_chain_proxy_vertex_shader;
        renodx::mods::swapchain::swap_chain_proxy_pixel_shader = __swap_chain_proxy_pixel_shader;

        // The settings below are read once at startup, so changes need a game restart.
        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainEncoding",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = "Output Format (restart)",
              .section = "Display Output",
              .labels = {"scRGB (FP16)", "HDR10 (PQ)"},
              .is_global = true,
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          const bool use_hdr10 = setting->GetValue() == 1.f;
          renodx::mods::swapchain::SetUseHDR10(use_hdr10);
          // ENCODING_PQ with BT.2020, or ENCODING_SCRGB with BT.709.
          shader_injection.swap_chain_encoding = use_hdr10 ? 4.f : 5.f;
          shader_injection.swap_chain_encoding_color_space = use_hdr10 ? 1.f : 0.f;
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainForceBorderless",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 1.f,
              .label = "Force Borderless (restart)",
              .section = "Display Output",
              .tooltip = "The HDR swapchain is flip-model, which is presented best as a borderless window.",
              .labels = {"Off", "On"},
              .is_global = true,
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          renodx::mods::swapchain::force_borderless = setting->GetValue() == 1.f;
          settings.push_back(setting);
        }

        {
          auto* setting = new renodx::utils::settings::Setting{
              .key = "SwapChainPreventFullscreen",
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 1.f,
              .label = "Prevent Exclusive Fullscreen (restart)",
              .section = "Display Output",
              .labels = {"Off", "On"},
              .is_global = true,
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          renodx::mods::swapchain::prevent_full_screen = setting->GetValue() == 1.f;
          settings.push_back(setting);
        }

        // Experimental, all off by default: which render targets FIFA 17 uses is not known yet.
        for (const auto& [key, format] : {
                 std::pair{"R8G8B8A8_TYPELESS", reshade::api::format::r8g8b8a8_typeless},
                 std::pair{"R8G8B8A8_UNORM", reshade::api::format::r8g8b8a8_unorm},
                 std::pair{"R8G8B8A8_UNORM_SRGB", reshade::api::format::r8g8b8a8_unorm_srgb},
                 std::pair{"R10G10B10A2_TYPELESS", reshade::api::format::r10g10b10a2_typeless},
                 std::pair{"R10G10B10A2_UNORM", reshade::api::format::r10g10b10a2_unorm},
                 std::pair{"R11G11B10_FLOAT", reshade::api::format::r11g11b10_float},
             }) {
          auto* setting = new renodx::utils::settings::Setting{
              .key = std::string("Upgrade_") + key,
              .value_type = renodx::utils::settings::SettingValueType::INTEGER,
              .default_value = 0.f,
              .label = key,
              .section = "Resource Upgrades (experimental, restart)",
              .labels = {"Off", "Output size", "Output ratio", "Any size"},
              .is_global = true,
          };
          setting->ReadFromConfig(renodx::utils::settings::global_name);
          settings.push_back(setting);

          const auto mode = setting->GetValue();
          if (mode == 0.f) continue;
          renodx::mods::swapchain::resource_upgrade_infos.push_back({
              .old_format = format,
              .new_format = reshade::api::format::r16g16b16a16_float,
              .ignore_size = mode == 3.f,
              .use_resource_view_cloning = true,
              .aspect_ratio = static_cast<float>(mode == 2.f
                                                     ? renodx::utils::resource::ResourceUpgradeInfo::BACK_BUFFER
                                                     : renodx::utils::resource::ResourceUpgradeInfo::ANY),
              .usage_include = reshade::api::resource_usage::render_target,
          });
        }

        initialized = true;
      }

      reshade::register_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);

      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::init_swapchain>(OnInitSwapchain);
      reshade::unregister_addon(h_module);
      break;
  }

  renodx::utils::settings::Use(fdw_reason, &settings, &OnPresetOff);
  renodx::mods::swapchain::Use(fdw_reason, &shader_injection);
  renodx::mods::shader::Use(fdw_reason, custom_shaders, &shader_injection);

  return TRUE;
}
