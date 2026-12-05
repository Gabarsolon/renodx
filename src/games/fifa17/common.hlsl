#ifndef SRC_FIFA17_COMMON_HLSL_
#define SRC_FIFA17_COMMON_HLSL_

#include "./shared.h"

// FIFA 17 (Frostbite 2015.4) bakes tone curve, color grade and user brightness into a 33^3 LUT. The final
// pass samples it with the PQ-encoded scene (scene 1.0 = 100 nits) and gets the finished sRGB picture.
// This reads that LUT the same way the game does.
float3 FifaSampleGrade(Texture3D<float4> lut, SamplerState lut_sampler, float3 scene) {
  float3 uvw = renodx::color::pq::EncodeSafe(scene, 100.f) * (32.f / 33.f) + (0.5f / 33.f);
  return lut.SampleLevel(lut_sampler, uvw, 0).rgb;
}

// untonemapped: linear scene right before the game's PQ encode.
// graded: the game's own result for this pixel (sRGB encoded, SDR).
// Returns the value to write in place of graded, in the intermediate encoding the swapchain pass expects.
float3 FifaToneMap(float3 untonemapped, float3 graded, Texture3D<float4> lut, SamplerState lut_sampler) {
  // Vanilla keeps this. It equals the game's value when Game Brightness equals UI Brightness.
  float3 color = renodx::color::srgb::DecodeSafe(graded);

  [branch]
  if (RENODX_TONE_MAP_TYPE != renodx::draw::TONE_MAP_TYPE_VANILLA) {
    // Scale the scene by what the game's curve does at mid gray, so highlights continue from its midtones.
    float mid_gray = renodx::color::y::from::BT709(
        renodx::color::srgb::DecodeSafe(FifaSampleGrade(lut, lut_sampler, 0.18f)));
    float3 scene = max(0, untonemapped) * clamp(mid_gray / 0.18f, 0.f, 3.f);

    // The game's grade is transferred onto the unclipped scene, relative to a neutral SDR rendering of it.
    color = renodx::draw::ToneMapPass(scene, color, renodx::tonemap::renodrt::NeutralSDR(scene));
  }

  return renodx::draw::RenderIntermediatePass(color);
}

#endif  // SRC_FIFA17_COMMON_HLSL_
