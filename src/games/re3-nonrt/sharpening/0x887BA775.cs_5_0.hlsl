// RE3 FidelityFX CAS (sharpen only, no scaling), rewritten from the captured shader.
// Pixel coordinates must stay integer typed: carrying their bits in float registers makes them
// denormals, which the GPU may flush to zero, so that the pass writes (almost) nothing.
#include "../shared.h"

cbuffer cbCAS : register(b0) {
  uint4 const0 : packoffset(c0);
  uint4 const1 : packoffset(c1);
}

Texture2D<float4> SrcImage : register(t0);
RWTexture2D<float4> OutputImage : register(u0);

void Sharpen(int2 position) {
  //    b
  //  d e f
  //    h
  float3 b = SrcImage.Load(int3(position + int2(0, -1), 0)).rgb;
  float3 d = SrcImage.Load(int3(position + int2(-1, 0), 0)).rgb;
  float3 e = SrcImage.Load(int3(position, 0)).rgb;
  float3 f = SrcImage.Load(int3(position + int2(1, 0), 0)).rgb;
  float3 h = SrcImage.Load(int3(position + int2(0, 1), 0)).rgb;

  float minimum = min(min(b.g, h.g), min(d.g, min(e.g, f.g)));
  float maximum = max(max(b.g, h.g), max(d.g, max(e.g, f.g)));

  // FidelityFX's reciprocal and square root approximations, as in the original.
  float amplitude = saturate(min(1.f - maximum, minimum) * asfloat(0x7ef07ebbu - asuint(maximum)));
  amplitude = asfloat((asuint(amplitude) >> 1u) + 0x1fbc4639u);
  float weight = asfloat(const1.x) * amplitude;

  float3 color = d * weight;
  color = b * weight + color;
  color = f * weight + color;
  color = h * weight + color;
  color += e;

  float total = weight * 4.f + 1.f;
  float reciprocal = asfloat(0x7ef19fffu - asuint(total));
  color *= reciprocal * (-reciprocal * total + 2.f);

  // CAS is an SDR filter: preserve its original clamp for Vanilla, but keep
  // the scene's HDR range until the later PQ output conversion.
  color = (RENODX_TONE_MAP_TYPE != 0.f ? max(color, 0.f) : saturate(color));
  OutputImage[position] = float4(color, 1.f);
}

[numthreads(64, 1, 1)]
void main(uint3 group_id : SV_GroupID, uint3 thread_id : SV_GroupThreadID) {
  // Each thread handles one pixel in each 8x8 quadrant of the group's 16x16 tile.
  uint index = thread_id.x;
  uint2 local = uint2((index >> 1u) & 7u, (index & 1u) | ((index >> 3u) & ~1u));
  int2 position = int2(group_id.xy * 16u + local);

  Sharpen(position);
  Sharpen(position + int2(8, 0));
  Sharpen(position + int2(8, 8));
  Sharpen(position + int2(0, 8));
}
