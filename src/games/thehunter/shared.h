#ifndef SRC_GAMES_THEHUNTER_SHARED_H_
#define SRC_GAMES_THEHUNTER_SHARED_H_

#define HUNTER_OUTPUT_SDR      0.f
#define HUNTER_OUTPUT_HDR10    1.f
#define HUNTER_INJECTION_MAGIC 12345.f

struct ShaderInjectData {
  float peak_white_nits;
  float diffuse_white_nits;
  float graphics_white_nits;
  float swap_chain_output_preset;
  float exposure;
  float color_grade_strength;
  float has_float_target;
  float injection_magic;
};

#ifdef __cplusplus
static_assert(sizeof(ShaderInjectData) == 32);
#else
cbuffer shader_injection : register(b13) {
  ShaderInjectData shader_injection : packoffset(c0);
}

#define RENODX_PEAK_WHITE_NITS          shader_injection.peak_white_nits
#define RENODX_DIFFUSE_WHITE_NITS       shader_injection.diffuse_white_nits
#define RENODX_GRAPHICS_WHITE_NITS      shader_injection.graphics_white_nits
#define RENODX_SWAP_CHAIN_OUTPUT_PRESET shader_injection.swap_chain_output_preset
#define RENODX_TONE_MAP_EXPOSURE        shader_injection.exposure
#define RENODX_COLOR_GRADE_STRENGTH     shader_injection.color_grade_strength
#define RENODX_GAMMA_CORRECTION         0.f
// Later motion blur/FSR and HUD composition use encoded color through UNORM
// views. Float clones need an explicit replacement for the sRGB RTV encoding.
#define RENODX_INTERMEDIATE_ENCODING    renodx::draw::ENCODING_SRGB
#define RENODX_SWAP_CHAIN_DECODING      renodx::draw::ENCODING_SRGB
#define RENODX_RENO_DRT_TONE_MAP_METHOD renodx::tonemap::renodrt::config::tone_map_method::REINHARD

#include "../../shaders/renodx.hlsl"
#endif

#endif  // SRC_GAMES_THEHUNTER_SHARED_H_
