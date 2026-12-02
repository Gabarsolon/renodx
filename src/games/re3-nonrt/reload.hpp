/* SPDX-License-Identifier: MIT */
#pragma once

#ifndef NDEBUG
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
#include <utility>
#include <vector>

#include <include/reshade.hpp>

#include "../../utils/shader.hpp"
#include "./core_api.h"
#include "./shared.h"
#include "./shader_payload.hpp"

namespace re3_hdr::reload {

static HMODULE loader = nullptr;
static std::shared_mutex gate;
static std::vector<reshade::api::device*> devices;
struct Replacement {
  std::uint32_t hash;
  std::vector<std::uint8_t> code;
};
// Runtime pipeline workers can retain borrowed spans from older generations.
// Keep their bytes in the permanent host until process exit.
static std::list<std::vector<Replacement>> generations;

static void OnInitDevice(reshade::api::device* device) {
  if (device->get_api() != reshade::api::device_api::d3d11) return;
  std::unique_lock lock(gate);
  devices.push_back(device);
  if (generations.empty()) return;
  for (const auto& shader : generations.back()) {
    renodx::utils::shader::AddRuntimeReplacement(device, shader.hash, shader.code);
  }
}

static void OnDestroyDevice(reshade::api::device* device) {
  std::unique_lock lock(gate);
  std::erase(devices, device);
}

static void OnPresent(reshade::api::command_queue*, reshade::api::swapchain*,
                      const reshade::api::rect*, const reshade::api::rect*,
                      std::uint32_t, const reshade::api::rect*) {
  // File I/O and DLL loading are deliberately outside DllMain.
  static std::shared_mutex poll_gate;
  std::unique_lock poll_lock(poll_gate, std::try_to_lock);
  if (!poll_lock.owns_lock()) return;
  static auto last_poll = std::chrono::steady_clock::time_point{};
  const auto now = std::chrono::steady_clock::now();
  if (now - last_poll < std::chrono::milliseconds(500)) return;
  last_poll = now;

  wchar_t module_path[32768] = {};
  if (GetModuleFileNameW(loader, module_path, 32768) == 0u) return;
  const auto folder = std::filesystem::path(module_path).parent_path();
  const auto source = folder / L"renodx-re3-nonrt-core.dll";
  std::error_code error;
  const auto stamp = std::filesystem::last_write_time(source, error);
  if (error) return;  // Missing payload retains the embedded baseline.
  const auto size = std::filesystem::file_size(source, error);
  if (error) return;
  static std::optional<std::filesystem::file_time_type> attempted_stamp;
  static std::uintmax_t attempted_size = 0;
  if (attempted_stamp == stamp && attempted_size == size) return;

  static std::uint64_t generation = 0;
  const auto shadow_dir = folder / L"renodx-re3-nonrt-loaded";
  std::filesystem::create_directories(shadow_dir, error);
  if (error) return;
  const auto shadow = shadow_dir / (L"core_" + std::to_wstring(GetCurrentProcessId())
                                    + L"_" + std::to_wstring(++generation) + L".dll");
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

  const auto module = LoadLibraryExW(shadow.c_str(), nullptr,
                                    LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
  const auto load_error = (module == nullptr ? GetLastError() : ERROR_SUCCESS);
  const auto get_core = (module == nullptr ? nullptr
                                          : reinterpret_cast<GetCore>(GetProcAddress(module, "RE3HDRGetCore")));
  const auto* core = (get_core == nullptr ? nullptr : get_core(CORE_VERSION, sizeof(Core)));
  bool accepted = core != nullptr && core->version == CORE_VERSION && core->size == sizeof(Core)
                  && core->injection_size == sizeof(ShaderInjectData) && core->shaders != nullptr
                  && core->shader_count == CORE.shader_count;
  std::vector<Replacement> replacements;
  if (accepted) {
    for (const auto& shader : std::span(core->shaders, core->shader_count)) {
      if (shader.code == nullptr || shader.size < 32u || shader.size > 4u * 1024u * 1024u
          || std::memcmp(shader.code, "DXBC", 4) != 0
          || std::ranges::none_of(SHADERS, [&](const auto& entry) { return entry.hash == shader.hash; })
          || std::ranges::any_of(replacements, [&](const auto& entry) { return entry.hash == shader.hash; })) {
        accepted = false;
        break;
      }
      replacements.push_back({.hash = shader.hash, .code = {shader.code, shader.code + shader.size}});
    }
  }
  // No callback, function pointer, resource, or bytecode span escapes the DLL.
  if (module != nullptr) {
    FreeLibrary(module);
  }
  std::filesystem::remove(shadow, error);

  if (accepted) {
    std::unique_lock lock(gate);
    accepted = !devices.empty();
    for (auto* device : devices) {
      for (const auto& code : replacements) {
        const auto read_uint = [&](std::size_t offset) {
          std::uint32_t value;
          std::memcpy(&value, code.code.data() + offset, sizeof(value));
          return value;
        };
        std::optional<std::uint32_t> stage;
        const auto chunk_count = read_uint(28u);
        if (chunk_count <= (code.code.size() - 32u) / 4u) {
          for (std::size_t index = 0u; index < chunk_count; ++index) {
            const auto offset = read_uint(32u + index * 4u);
            if (offset > code.code.size() - 8u) break;
            const auto length = read_uint(offset + 4u);
            if (length > code.code.size() - offset - 8u) break;
            if (length >= 8u && (std::memcmp(code.code.data() + offset, "SHDR", 4u) == 0
                                 || std::memcmp(code.code.data() + offset, "SHEX", 4u) == 0)) {
              stage = read_uint(offset + 8u) >> 16u;
              break;
            }
          }
        }
        auto* native_device = reinterpret_cast<ID3D11Device*>(device->get_native());
        HRESULT result = E_INVALIDARG;
        if (stage == 0u) {
          ID3D11PixelShader* shader = nullptr;
          result = native_device->CreatePixelShader(code.code.data(), code.code.size(), nullptr, &shader);
          if (shader != nullptr) {
            shader->Release();
          }
        } else if (stage == 5u) {
          ID3D11ComputeShader* shader = nullptr;
          result = native_device->CreateComputeShader(code.code.data(), code.code.size(), nullptr, &shader);
          if (shader != nullptr) {
            shader->Release();
          }
        }
        if (FAILED(result)) {
          accepted = false;
          break;
        }
      }
      if (!accepted) break;
    }
    if (accepted) {
      generations.push_back(std::move(replacements));
      for (auto* device : devices) {
        for (const auto& shader : generations.back()) {
          renodx::utils::shader::AddRuntimeReplacement(device, shader.hash, shader.code);
        }
      }
    }
  }
  std::ofstream log(folder / L"renodx-re3-nonrt-loader.log", std::ios::app);
  log << (accepted ? "Loaded shader core generation " : "Rejected shader core generation ")
      << generation << " pid=" << GetCurrentProcessId() << " load_error=" << load_error << '\n';
}

static void Use(DWORD reason, HMODULE module) {
  switch (reason) {
    case DLL_PROCESS_ATTACH:
      loader = module;
      reshade::register_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::register_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
      reshade::register_event<reshade::addon_event::present>(OnPresent);
      break;
    case DLL_PROCESS_DETACH:
      reshade::unregister_event<reshade::addon_event::init_device>(OnInitDevice);
      reshade::unregister_event<reshade::addon_event::destroy_device>(OnDestroyDevice);
      reshade::unregister_event<reshade::addon_event::present>(OnPresent);
      break;
  }
}

}  // namespace re3_hdr::reload
#endif
