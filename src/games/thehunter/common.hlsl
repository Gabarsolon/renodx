#ifndef SRC_GAMES_THEHUNTER_COMMON_HLSL_
#define SRC_GAMES_THEHUNTER_COMMON_HLSL_

#include "./shared.h"

static const int HUNTER_TONE_MAP_FILMIC = 0;
static const int HUNTER_TONE_MAP_REINHARD = 1;
static const int HUNTER_TONE_MAP_EXPONENTIAL = 2;

float4 ToneMapScene(float3 scene, float3 graded_sdr, float3 neutral_sdr,
                    float4 curve, float2 black_curve, float3 white_balance,
                    float2 final_gain, int tone_map_method) {
  // Match the vanilla neutral gray anchor using the actual per-scene filmic
  // coefficients. Do not copy Just Cause 4's unrelated fixed exposure scale.
  float gray_output = 0.18f / max(white_balance.y, 0.000001f);
  float gray_input;
  if (tone_map_method == HUNTER_TONE_MAP_REINHARD) {
    float white_squared = max(curve.x * curve.x, 0.000001f);
    float b = 1.f - gray_output;
    gray_input = 2.f * gray_output / max(b + sqrt(b * b + 4.f * gray_output / white_squared), 0.000001f);
  } else if (tone_map_method == HUNTER_TONE_MAP_EXPONENTIAL) {
    gray_input = -log2(max(1.f - gray_output, 0.000001f)) / max(curve.x, 0.000001f);
  } else {
    gray_output += black_curve.x / max(black_curve.y, 0.000001f);
    float a = curve.x * (1.f - gray_output);
    float b = curve.y * (curve.z - gray_output);
    float c = curve.w * (black_curve.x - black_curve.y * gray_output);
    float discriminant = max(b * b - 4.f * a * c, 0.f);
    gray_input = (abs(a) > 0.000001f)
                     ? (-b + sqrt(discriminant)) / (2.f * a)
                     : -c / ((abs(b) > 0.000001f) ? b : 0.000001f);
  }
  float scene_scale = (gray_input > 0.000001f && isfinite(gray_input))
                          ? 0.18f / gray_input
                          : 1.f;

  // Each variant supplies its original neutral/graded SDR references, retaining
  // its LUT crossfade, film grain and caustics without sampling either LUT twice.
  float3 hdr = renodx::draw::ToneMapPass(max(scene, 0.f) * scene_scale, graded_sdr, neutral_sdr);
  hdr = max(hdr * final_gain.x + final_gain.y, 0.f);

  // The original alpha is an SDR luma signal consumed by later post effects.
  // Keep that role separate from the extended RGB highlight range.
  float3 vanilla_output = saturate(graded_sdr * final_gain.x + final_gain.y);
  float alpha = sqrt(dot(vanilla_output, float3(0.299f, 0.587f, 0.114f)));
  return float4(renodx::draw::RenderIntermediatePass(hdr), alpha);
}

#endif  // SRC_GAMES_THEHUNTER_COMMON_HLSL_
