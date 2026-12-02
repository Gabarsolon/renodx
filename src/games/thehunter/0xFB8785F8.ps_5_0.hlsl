/* SPDX-License-Identifier: MIT */
#include "./common.hlsl"

cbuffer GlobalConstants : register(b0)
{
  float4 Globals[99] : packoffset(c0);
}

cbuffer cbConsts : register(b1)
{
  float4 Consts[18] : packoffset(c0);
}

SamplerState SceneTexture_s : register(s0);
SamplerState BlurredSceneTexture_s : register(s1);
SamplerState DepthTexture_s : register(s2);
SamplerState BloomTexture_s : register(s3);
SamplerState SecondaryBloomTexture_s : register(s4);
SamplerState DisplacementMap_s : register(s5);
SamplerState CausticsMap_s : register(s6);
SamplerState FilmGrainTexture_s : register(s8);
SamplerState EdgeFadeTexture_s : register(s9);
SamplerState LensDirtTexture_s : register(s10);
SamplerState ColorCorrectionTexture_s : register(s11);
SamplerState ColorCorrectionTextureFade_s : register(s12);
SamplerState BokehFocusTexture_s : register(s14);
Texture2D<float4> SceneTexture : register(t0);
Texture2D<float4> BlurredSceneTexture : register(t1);
Texture2D<float4> DepthTexture : register(t2);
Texture2D<float4> BloomTexture : register(t3);
Texture2D<float4> SecondaryBloomTexture : register(t4);
Texture2D<float4> DisplacementMap : register(t5);
Texture2D<float4> CausticsMap : register(t6);
Texture2D<float4> FilmGrainTexture : register(t8);
Texture2D<float4> EdgeFadeTexture : register(t9);
Texture2D<float4> LensDirtTexture : register(t10);
Texture3D<float4> ColorCorrectionTexture : register(t11);
Texture3D<float4> ColorCorrectionTextureFade : register(t12);
Texture2D<float4> BokehFocusTexture : register(t14);


// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_Position0,
  float4 v1 : TEXCOORD0,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3,r4,r5,r6;
  uint4 bitmask, uiDest;
  float4 fDest;

  r0.x = cmp(0 < Consts[13].w);
  r0.yz = float2(-0.5,-0.5) + v1.xy;
  r1.x = Globals[8].w / Globals[8].z;
  r1.zw = v1.xy * float2(2,1) + float2(-1,-0.5);
  r1.y = 2;
  r1.xy = r1.zw * r1.xy;
  r0.w = dot(r1.xy, r1.xy);
  r1.x = Consts[13].w * r0.w;
  r0.w = Consts[13].w * r0.w + -Consts[13].w;
  r0.w = 1 + r0.w;
  r2.xy = r0.yz * r0.ww + float2(0.5,0.5);
  r2.z = saturate(r1.x * 3 + Consts[0].z);
  r1.xy = v1.xy;
  r1.z = Consts[0].z;
  r0.xyz = r0.xxx ? r2.xyz : r1.xyz;
  r1.xy = DisplacementMap.Sample(DisplacementMap_s, v1.zw).xy;
  r1.xy = r1.xy * float2(2,2) + float2(-1,-1);
  r0.xy = r1.xy * float2(0.00999999978,0.00999999978) + r0.xy;
  r0.w = DepthTexture.Sample(DepthTexture_s, r0.xy).x;
  r1.x = r0.w * Consts[2].z + Consts[2].w;
  r1.x = 1 / r1.x;
  r2.xyzw = Consts[6].xyzw * r0.yyyy;
  r2.xyzw = r0.xxxx * Consts[5].xyzw + r2.xyzw;
  r2.xyzw = r0.wwww * Consts[7].xyzw + r2.xyzw;
  r2.xyzw = Consts[8].xyzw + r2.xyzw;
  r2.xyzw = r2.yxyz / r2.wwww;
  r1.yzw = -Globals[4].xyz + r2.yzw;
  r0.w = dot(r1.yzw, r1.yzw);
  r0.w = rsqrt(r0.w);
  r0.w = saturate(r1.z * r0.w);
  r1.yzw = BloomTexture.Sample(BloomTexture_s, r0.xy).xyz;
  r3.xyz = SecondaryBloomTexture.Sample(SecondaryBloomTexture_s, r0.xy).xyz;
  r4.xyz = SceneTexture.Sample(SceneTexture_s, r0.xy).xyz;
  r3.w = cmp(0 < Consts[0].x);
  if (r3.w != 0) {
    r5.xy = float2(-0.5,-0.5) + r0.xy;
    r5.zw = -Consts[0].xx * r5.xy + r0.xy;
    r6.x = BlurredSceneTexture.Sample(BlurredSceneTexture_s, r5.zw).x;
    r6.y = BlurredSceneTexture.Sample(BlurredSceneTexture_s, r0.xy).y;
    r5.xy = Consts[0].xx * r5.xy + r0.xy;
    r6.z = BlurredSceneTexture.Sample(BlurredSceneTexture_s, r5.xy).z;
  } else {
    r6.xyz = BlurredSceneTexture.Sample(BlurredSceneTexture_s, r0.xy).xyz;
  }
  r0.w = r0.w * r0.w;
  r0.w = r0.w * Consts[13].x + 1;
  r1.x = saturate(r1.x * Consts[4].x + -Consts[4].y);
  r0.w = r1.x / r0.w;
  r0.z = saturate(r0.w * Consts[0].w + r0.z);
  r0.z = -0.100000001 + r0.z;
  r0.z = saturate(16 * r0.z);
  r0.w = BokehFocusTexture.Sample(BokehFocusTexture_s, r0.xy).x;
  r0.w = saturate(16 * r0.w);
  r0.z = r0.z + r0.w;
  r0.z = min(1, r0.z);
  r5.xyz = r6.xyz + -r4.xyz;
  r4.xyz = r0.zzz * r5.xyz + r4.xyz;
  r5.xyz = LensDirtTexture.Sample(LensDirtTexture_s, r0.xy).xyz;
  r5.xyz = r5.xyz * Consts[3].zzz + Consts[3].yyy;
  r3.xyz = r5.xyz * r3.xyz;
  r1.xyz = r1.yzw * Consts[3].xxx + r3.xyz;
  r1.xyz = r4.xyz * Consts[2].xxx + r1.xyz;
  r3.xyz = EdgeFadeTexture.Sample(EdgeFadeTexture_s, v1.xy).xyz;
  r3.xyz = float3(-1,-1,-1) + r3.xyz;
  r3.xyz = Consts[2].yyy * r3.xyz + float3(1,1,1);
  r1.xyz = r3.xyz * r1.xyz;
  r0.z = cmp(0 < Consts[17].y);
  r0.xy = r0.xy * float2(2,2) + float2(-1,-1);
  r0.xy = Consts[16].xy + r0.xy;
  r0.x = r0.x / Consts[17].x;
  r0.x = dot(r0.xy, r0.xy);
  r0.x = sqrt(r0.x);
  r0.x = saturate(-Consts[16].z + r0.x);
  r0.x = saturate(Consts[16].w * r0.x);
  r0.x = -r0.x * Consts[17].y + 1;
  r0.xyw = r1.xyz * r0.xxx;
  r0.xyz = r0.zzz ? r0.xyw : r1.xyz;
  float3 hdr_scene = r0.xyz;
  r1.xyz = Consts[10].xxx * r0.xyz;
  r1.xyz = Consts[10].zzz * Consts[10].yyy + r1.xyz;
  r3.xy = Consts[11].xy * Consts[10].ww;
  r1.xyz = r0.xyz * r1.xyz + r3.xxx;
  r3.xzw = Consts[10].xxx * r0.xyz + Consts[10].yyy;
  r0.xyz = r0.xyz * r3.xzw + r3.yyy;
  r0.xyz = r1.xyz / r0.xyz;
  r0.w = Consts[11].x / Consts[11].y;
  r0.xyz = r0.xyz + -r0.www;
  r0.xyz = Consts[1].xyz * r0.xyz;
  r0.w = Globals[7].w + -r2.x;
  r0.w = saturate(0.00499999989 * r0.w);
  r0.w = 1 + -r0.w;
  r1.xyz = Globals[4].xyz + -r2.yzw;
  r1.x = dot(r1.xyz, r1.xyz);
  r1.x = 0.00200000009 * r1.x;
  r1.x = 1 / r1.x;
  r1.y = max(0.100000001, r0.w);
  r1.z = 0.200000003 + Globals[6].y;
  r1.z = max(0.100000001, r1.z);
  r1.z = 4 * r1.z;
  r1.xz = min(float2(0.400000006,1), r1.xz);
  r2.xyzw = -r2.zzzz * float4(0.25,0.25,0.25,0.25) + r2.ywyw;
  r1.w = r0.w * -7.79999971 + 8.89999962;
  r1.w = floor(r1.w);
  r2.xyzw = r2.xyzw / r1.wwww;
  r2.xyzw = float4(0.300000012,0.300000012,0.0799999982,0.0799999982) * r2.xyzw;
  r1.w = CausticsMap.Sample(CausticsMap_s, r2.xy).w;
  r2.x = CausticsMap.Sample(CausticsMap_s, r2.zw).w;
  r1.w = r1.w * 0.5 + r2.x;
  r1.w = r1.w + r1.w;
  r0.w = r0.w * 2 + 2;
  r1.x = r1.x * r1.y;
  r1.x = r1.x * r1.z;
  r1.y = log2(r1.w);
  r0.w = r1.y * r0.w;
  r0.w = exp2(r0.w);
  r0.w = r1.x * r0.w + 1;
  hdr_scene *= r0.www;
  r0.xyz = saturate(r0.xyz * r0.www);
  float3 neutral_sdr = r0.xyz;
  r0.xyz = sqrt(r0.xyz);
  r0.xyz = r0.xyz * float3(0.96875,0.96875,0.96875) + float3(0.015625,0.015625,0.015625);
  r1.xyz = ColorCorrectionTexture.Sample(ColorCorrectionTexture_s, r0.xyz).xyz;
  r0.xyz = ColorCorrectionTextureFade.Sample(ColorCorrectionTextureFade_s, r0.xyz).xyz;
  r0.xyz = r0.xyz + -r1.xyz;
  r0.xyz = Consts[1].www * r0.xyz + r1.xyz;
  r1.xy = v1.xy * float2(4,2) + Consts[12].zw;
  r0.w = FilmGrainTexture.Sample(FilmGrainTexture_s, r1.xy).x;
  r0.w = -0.5 + r0.w;
  r0.xyz = r0.www * Consts[0].yyy + r0.xyz;
  r0.xyz = r0.xyz * r0.xyz;
  [branch]
  if (shader_injection.injection_magic == HUNTER_INJECTION_MAGIC &&
      shader_injection.has_float_target != 0.f && shader_injection.peak_white_nits > 1.f &&
      shader_injection.swap_chain_output_preset == HUNTER_OUTPUT_HDR10) {
    o0 = ToneMapScene(hdr_scene, r0.xyz, neutral_sdr, Consts[10], Consts[11].xy,
                     Consts[1].xyz, Consts[12].xy, HUNTER_TONE_MAP_FILMIC);
    return;
  }

  r0.xyz = saturate(r0.xyz * Consts[12].xxx + Consts[12].yyy);
  r0.w = dot(r0.xyz, float3(0.298999995,0.587000012,0.114));
  o0.w = sqrt(r0.w);
  o0.xyz = (shader_injection.injection_magic == HUNTER_INJECTION_MAGIC &&
            shader_injection.has_float_target != 0.f)
               ? renodx::color::srgb::EncodeSafe(r0.xyz)
               : r0.xyz;
  return;
}