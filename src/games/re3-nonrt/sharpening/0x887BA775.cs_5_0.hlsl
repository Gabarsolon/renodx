// RE3 CAS, repaired from the captured decompilation and checked against the original on D3D11 WARP.
// Integer registers and reciprocal/sqrt bit approximations retain their native bit interpretation.
#include "../shared.h"

// ---- Created with 3Dmigoto v1.3.16 on Wed Dec 02 19:22:50 2026

cbuffer cbCAS : register(b0)
{
  uint4 const0 : packoffset(c0);
  uint4 const1 : packoffset(c1);
}

Texture2D<float4> SrcImage : register(t0);
RWTexture2D<float4> OutputImage : register(u0);


// 3Dmigoto declarations
#define cmp -


[numthreads(64, 1, 1)]
void main(uint3 vThreadGroupID : SV_GroupID, uint3 vThreadIDInGroup : SV_GroupThreadID)
{
  float4 r0,r1,r2,r3,r4,r5,r6;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.zw = float2(0,0);
  r1.x = asfloat(vThreadIDInGroup.x >> 3u);
  r1.y = asfloat((vThreadIDInGroup.x & 1u) | (asuint(r1.x) & ~1u));
  r1.x = asfloat((vThreadIDInGroup.x >> 1u) & 7u);
  r1.xz = asfloat(int2(vThreadGroupID.xy) * int2(16,16) + asint(r1.xy));
  r2.xyzw = asfloat(asint(r1.xzxz) + int4(0,1,1,0));
  r0.xy = r2.zw;
  r0.xyz = SrcImage.Load(asint(r0.xyz)).xyz;
  r1.yw = float2(0,0);
  r3.xyz = SrcImage.Load(asint(r1.xzy)).xyz;
  r0.w = min(r3.y, r0.y);
  r4.zw = float2(0,0);
  r5.xyzw = asfloat(asint(r1.xzxz) + int4(0,-1,-1,0));
  r4.xy = r5.zw;
  r4.xyz = SrcImage.Load(asint(r4.xyz)).xyz;
  r0.w = min(r4.y, r0.w);
  r5.zw = float2(0,0);
  r5.xyz = SrcImage.Load(asint(r5.xyz)).xyz;
  r2.zw = float2(0,0);
  r2.xyz = SrcImage.Load(asint(r2.xyz)).xyz;
  r2.w = min(r5.y, r2.y);
  r0.w = min(r2.w, r0.w);
  r2.w = max(r3.y, r0.y);
  r2.w = max(r4.y, r2.w);
  r3.w = max(r5.y, r2.y);
  r2.w = max(r3.w, r2.w);
  r3.w = 1 + -r2.w;
  r2.w = asfloat(0x7ef07ebbu - asuint(r2.w));
  r0.w = min(r3.w, r0.w);
  r0.w = saturate(r0.w * r2.w);
  r0.w = asfloat(asuint(r0.w) >> 1u);
  r0.w = asfloat(asuint(r0.w) + 0x1fbc4639u);
  r0.w = asfloat(const1.x) * r0.w;
  r4.xyz = r4.xyz * r0.www;
  r4.xyz = r5.xyz * r0.www + r4.xyz;
  r0.xyz = r0.xyz * r0.www + r4.xyz;
  r0.xyz = r2.xyz * r0.www + r0.xyz;
  r0.w = r0.w * 4 + 1;
  r0.xyz = r0.xyz + r3.xyz;
  r2.x = asfloat(0x7ef19fffu - asuint(r0.w));
  r0.w = -r2.x * r0.w + 2;
  r0.w = r2.x * r0.w;
  // CAS is an SDR filter: preserve its original clamp for Vanilla, but keep
  // the scene's HDR range until the later PQ output conversion.
  r0.xyz *= r0.www;
  r0.xyz = (RENODX_TONE_MAP_TYPE != 0.f ? max(r0.xyz, 0.f) : saturate(r0.xyz));
  r0.w = 1;
  OutputImage[asuint(r1.xz)] = r0.xyzw;
  r0.zw = float2(0,0);
  r1.xy = asfloat(asint(r1.xz) + int2(8,8));
  r0.xy = asfloat(asint(r1.xz) + int2(1,0));
  r0.xyz = SrcImage.Load(asint(r0.xyz)).xyz;
  r1.w = 0;
  r2.xyz = SrcImage.Load(asint(r1.xzw)).xyz;
  r3.xyz = SrcImage.Load(asint(r1.xyw)).xyz;
  r0.w = min(r2.y, r0.y);
  r4.zw = float2(0,0);
  r4.xy = asfloat(asint(r1.xz) + int2(-1,0));
  r4.xyz = SrcImage.Load(asint(r4.xyz)).xyz;
  r0.w = min(r4.y, r0.w);
  r5.zw = float2(0,0);
  r5.xy = asfloat(asint(r1.xz) + int2(0,-1));
  r5.xyz = SrcImage.Load(asint(r5.xyz)).xyz;
  r6.zw = float2(0,0);
  r6.xy = asfloat(asint(r1.xz) + int2(0,1));
  r6.xyz = SrcImage.Load(asint(r6.xyz)).xyz;
  r2.w = min(r6.y, r5.y);
  r0.w = min(r2.w, r0.w);
  r2.w = max(r2.y, r0.y);
  r2.w = max(r4.y, r2.w);
  r3.w = max(r6.y, r5.y);
  r2.w = max(r3.w, r2.w);
  r3.w = 1 + -r2.w;
  r2.w = asfloat(0x7ef07ebbu - asuint(r2.w));
  r0.w = min(r3.w, r0.w);
  r0.w = saturate(r0.w * r2.w);
  r0.w = asfloat(asuint(r0.w) >> 1u);
  r0.w = asfloat(asuint(r0.w) + 0x1fbc4639u);
  r0.w = asfloat(const1.x) * r0.w;
  r4.xyz = r4.xyz * r0.www;
  r4.xyz = r5.xyz * r0.www + r4.xyz;
  r0.xyz = r0.xyz * r0.www + r4.xyz;
  r0.xyz = r6.xyz * r0.www + r0.xyz;
  r0.w = r0.w * 4 + 1;
  r0.xyz = r0.xyz + r2.xyz;
  r2.x = asfloat(0x7ef19fffu - asuint(r0.w));
  r0.w = -r2.x * r0.w + 2;
  r0.w = r2.x * r0.w;
  // CAS is an SDR filter: preserve its original clamp for Vanilla, but keep
  // the scene's HDR range until the later PQ output conversion.
  r0.xyz *= r0.www;
  r0.xyz = (RENODX_TONE_MAP_TYPE != 0.f ? max(r0.xyz, 0.f) : saturate(r0.xyz));
  r0.w = 1;
  OutputImage[asuint(r1.xz)] = r0.xyzw;
  r0.zw = float2(0,0);
  r2.xyzw = asfloat(asint(r1.xyxy) + int4(0,1,1,0));
  r0.xy = r2.zw;
  r0.xyz = SrcImage.Load(asint(r0.xyz)).xyz;
  r0.w = min(r3.y, r0.y);
  r4.zw = float2(0,0);
  r5.xyzw = asfloat(asint(r1.xyxy) + int4(0,-1,-1,0));
  r4.xy = r5.zw;
  r4.xyz = SrcImage.Load(asint(r4.xyz)).xyz;
  r0.w = min(r4.y, r0.w);
  r5.zw = float2(0,0);
  r5.xyz = SrcImage.Load(asint(r5.xyz)).xyz;
  r2.zw = float2(0,0);
  r2.xyz = SrcImage.Load(asint(r2.xyz)).xyz;
  r2.w = min(r5.y, r2.y);
  r0.w = min(r2.w, r0.w);
  r2.w = max(r3.y, r0.y);
  r2.w = max(r4.y, r2.w);
  r3.w = max(r5.y, r2.y);
  r2.w = max(r3.w, r2.w);
  r3.w = 1 + -r2.w;
  r2.w = asfloat(0x7ef07ebbu - asuint(r2.w));
  r0.w = min(r3.w, r0.w);
  r0.w = saturate(r0.w * r2.w);
  r0.w = asfloat(asuint(r0.w) >> 1u);
  r0.w = asfloat(asuint(r0.w) + 0x1fbc4639u);
  r0.w = asfloat(const1.x) * r0.w;
  r4.xyz = r4.xyz * r0.www;
  r4.xyz = r5.xyz * r0.www + r4.xyz;
  r0.xyz = r0.xyz * r0.www + r4.xyz;
  r0.xyz = r2.xyz * r0.www + r0.xyz;
  r0.w = r0.w * 4 + 1;
  r0.xyz = r0.xyz + r3.xyz;
  r2.x = asfloat(0x7ef19fffu - asuint(r0.w));
  r0.w = -r2.x * r0.w + 2;
  r0.w = r2.x * r0.w;
  // CAS is an SDR filter: preserve its original clamp for Vanilla, but keep
  // the scene's HDR range until the later PQ output conversion.
  r0.xyz *= r0.www;
  r0.xyz = (RENODX_TONE_MAP_TYPE != 0.f ? max(r0.xyz, 0.f) : saturate(r0.xyz));
  r0.w = 1;
  OutputImage[asuint(r1.xy)] = r0.xyzw;
  r0.xyzw = asfloat(asint(r1.xyxy) + int4(-9,0,-7,0));
  r2.xy = r0.zw;
  r2.zw = float2(0,0);
  r2.xyz = SrcImage.Load(asint(r2.xyz)).xyz;
  r3.xyz = asfloat(asint(r1.xxy) + int3(-8,-8,-1));
  r4.xy = asfloat(asint(r1.xy) + int2(-8,1));
  r3.w = 0;
  r1.xzw = r3.xww;
  r3.xyz = SrcImage.Load(asint(r3.yzw)).xyz;
  r5.xyz = SrcImage.Load(asint(r1.xyz)).xyz;
  r1.z = min(r5.y, r2.y);
  r0.zw = float2(0,0);
  r0.xyz = SrcImage.Load(asint(r0.xyz)).xyz;
  r0.w = min(r0.y, r1.z);
  r4.zw = float2(0,0);
  r4.xyz = SrcImage.Load(asint(r4.xyz)).xyz;
  r1.z = min(r4.y, r3.y);
  r0.w = min(r1.z, r0.w);
  r1.z = max(r4.y, r3.y);
  r1.w = max(r5.y, r2.y);
  r1.w = max(r1.w, r0.y);
  r1.z = max(r1.w, r1.z);
  r1.w = 1 + -r1.z;
  r1.z = asfloat(0x7ef07ebbu - asuint(r1.z));
  r0.w = min(r1.w, r0.w);
  r0.w = saturate(r0.w * r1.z);
  r0.w = asfloat(asuint(r0.w) >> 1u);
  r0.w = asfloat(asuint(r0.w) + 0x1fbc4639u);
  r0.w = asfloat(const1.x) * r0.w;
  r0.xyz = r0.xyz * r0.www;
  r0.xyz = r3.xyz * r0.www + r0.xyz;
  r0.xyz = r2.xyz * r0.www + r0.xyz;
  r0.xyz = r4.xyz * r0.www + r0.xyz;
  r0.w = r0.w * 4 + 1;
  r0.xyz = r0.xyz + r5.xyz;
  r1.z = asfloat(0x7ef19fffu - asuint(r0.w));
  r0.w = -r1.z * r0.w + 2;
  r0.w = r1.z * r0.w;
  // CAS is an SDR filter: preserve its original clamp for Vanilla, but keep
  // the scene's HDR range until the later PQ output conversion.
  r0.xyz *= r0.www;
  r0.xyz = (RENODX_TONE_MAP_TYPE != 0.f ? max(r0.xyz, 0.f) : saturate(r0.xyz));
  r0.w = 1;
  OutputImage[asuint(r1.xy)] = r0.xyzw;
  return;
}