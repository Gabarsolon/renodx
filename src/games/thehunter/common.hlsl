#ifndef SRC_GAMES_THEHUNTER_COMMON_HLSL_
#define SRC_GAMES_THEHUNTER_COMMON_HLSL_

#include "./shared.h"

float4 ToneMapScene(float3 scene, Texture3D<float4> grading_lut, SamplerState grading_sampler,
                    float4 curve, float2 black_curve, float3 white_balance, float2 final_gain) {
  // Match the vanilla neutral gray anchor using the actual per-scene filmic
  // coefficients. Do not copy Just Cause 4's unrelated fixed exposure scale.
  float black_offset = black_curve.x / max(black_curve.y, 0.000001f);
  float gray_output = 0.18f / max(white_balance.y, 0.000001f) + black_offset;
  float a = curve.x * (1.f - gray_output);
  float b = curve.y * (curve.z - gray_output);
  float c = curve.w * (black_curve.x - black_curve.y * gray_output);
  float discriminant = max(b * b - 4.f * a * c, 0.f);
  float gray_input = (abs(a) > 0.000001f)
                        ? (-b + sqrt(discriminant)) / (2.f * a)
                        : -c / ((abs(b) > 0.000001f) ? b : 0.000001f);
  float scene_scale = (gray_input > 0.000001f && isfinite(gray_input))
                          ? 0.18f / gray_input
                          : 1.f;

  // This is the game's analytic SDR curve, not a clipped scene-linear input.
  // Preserve its exact gamma-2 LUT addressing and hardware trilinear sample.
  float3 neutral_sdr = (scene * (curve.x * scene + curve.z * curve.y)
                           + curve.w * black_curve.x)
                          / max(scene * (curve.x * scene + curve.y)
                                    + curve.w * black_curve.y,
                                0.000001f)
                      - black_offset;
  neutral_sdr = saturate(neutral_sdr * white_balance);
  float3 lut_address = sqrt(neutral_sdr) * (31.f / 32.f) + (0.5f / 32.f);
  float3 graded_sdr = grading_lut.Sample(grading_sampler, lut_address).rgb;
  graded_sdr *= graded_sdr;

  float3 hdr = renodx::draw::ToneMapPass(max(scene, 0.f) * scene_scale, graded_sdr, neutral_sdr);
  hdr = max(hdr * final_gain.x + final_gain.y, 0.f);

  // The original alpha is an SDR luma signal consumed by later post effects.
  // Keep that role separate from the extended RGB highlight range.
  float3 vanilla_output = saturate(graded_sdr * final_gain.x + final_gain.y);
  float alpha = sqrt(dot(vanilla_output, float3(0.299f, 0.587f, 0.114f)));
  return float4(renodx::draw::RenderIntermediatePass(hdr), alpha);
}

#endif  // SRC_GAMES_THEHUNTER_COMMON_HLSL_
