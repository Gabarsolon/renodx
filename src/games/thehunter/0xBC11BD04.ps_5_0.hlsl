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
SamplerState FilmGrainTexture_s : register(s8);
SamplerState EdgeFadeTexture_s : register(s9);
SamplerState LensDirtTexture_s : register(s10);
SamplerState ColorCorrectionTexture_s : register(s11);
SamplerState ColorCorrectionTextureFade_s : register(s12);
SamplerState HeatHazeTexture_s : register(s13);
SamplerState BokehFocusTexture_s : register(s14);
Texture2D<float4> SceneTexture : register(t0);
Texture2D<float4> BlurredSceneTexture : register(t1);
Texture2D<float4> DepthTexture : register(t2);
Texture2D<float4> BloomTexture : register(t3);
Texture2D<float4> SecondaryBloomTexture : register(t4);
Texture2D<float4> FilmGrainTexture : register(t8);
Texture2D<float4> EdgeFadeTexture : register(t9);
Texture2D<float4> LensDirtTexture : register(t10);
Texture3D<float4> ColorCorrectionTexture : register(t11);
Texture3D<float4> ColorCorrectionTextureFade : register(t12);
Texture2D<float4> HeatHazeTexture : register(t13);
Texture2D<float4> BokehFocusTexture : register(t14);


// 3Dmigoto declarations
#define cmp -


void main(
  float4 v0 : SV_Position0,
  float4 v1 : TEXCOORD0,
  out float4 o0 : SV_Target0)
{
  float4 r0,r1,r2,r3,r4,r5;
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
  r0.w = DepthTexture.Sample(DepthTexture_s, r0.xy).x;
  r1.x = r0.w * Consts[2].z + Consts[2].w;
  r1.x = 1 / r1.x;
  r2.xyzw = Consts[6].xyzw * r0.yyyy;
  r2.xyzw = r0.xxxx * Consts[5].xyzw + r2.xyzw;
  r2.xyzw = r0.wwww * Consts[7].xyzw + r2.xyzw;
  r2.xyzw = Consts[8].xyzw + r2.xyzw;
  r1.yzw = r2.xzy / r2.www;
  r1.yzw = -Globals[4].xzy + r1.yzw;
  r0.w = dot(r1.yzw, r1.yzw);
  r0.w = rsqrt(r0.w);
  r1.yzw = r1.wyz * r0.www;
  r0.w = min(abs(r1.z), abs(r1.w));
  r2.x = max(abs(r1.z), abs(r1.w));
  r2.x = 1 / r2.x;
  r0.w = r2.x * r0.w;
  r2.x = r0.w * r0.w;
  r2.y = r2.x * 0.0208350997 + -0.0851330012;
  r2.y = r2.x * r2.y + 0.180141002;
  r2.y = r2.x * r2.y + -0.330299497;
  r2.x = r2.x * r2.y + 0.999866009;
  r2.y = r2.x * r0.w;
  r2.z = cmp(abs(r1.w) < abs(r1.z));
  r2.y = r2.y * -2 + 1.57079637;
  r2.y = r2.z ? r2.y : 0;
  r0.w = r0.w * r2.x + r2.y;
  r2.x = cmp(-r1.w < r1.w);
  r2.x = r2.x ? -3.141593 : 0;
  r0.w = r2.x + r0.w;
  r2.x = min(-r1.z, -r1.w);
  r1.z = max(-r1.z, -r1.w);
  r1.w = cmp(r2.x < -r2.x);
  r1.z = cmp(r1.z >= -r1.z);
  r1.z = r1.z ? r1.w : 0;
  r0.w = r1.z ? -r0.w : r0.w;
  r0.w = 3.14159012 + r0.w;
  r2.x = 0.159155071 * r0.w;
  r0.w = abs(r1.y) * 0.5 + 0.5;
  r2.y = -r1.y * r0.w;
  r0.w = saturate(Consts[15].z * r1.x);
  r1.x = Consts[15].x * r0.w;
  r1.z = saturate(-r1.y);
  r1.z = r1.z * r1.z;
  r1.z = r1.z * Consts[15].y + 1;
  r1.z = 1 / r1.z;
  r1.x = r1.x * r1.z;
  r2.xyzw = -Consts[14].xyzw + r2.xyxy;
  r2.xyzw = float4(8,3,25,8) * r2.xyzw;
  r2.zw = HeatHazeTexture.Sample(HeatHazeTexture_s, r2.zw).yw;
  r2.zw = float2(-0.5,-0.5) + r2.zw;
  r3.yz = float2(0.75,0.75) * r2.zw;
  r2.xyz = HeatHazeTexture.Sample(HeatHazeTexture_s, r2.xy).xyw;
  r3.w = -0;
  r2.xyz = r2.xyz + r3.wyz;
  r2.xyz = float3(0,-0.5,-0.5) + r2.xyz;
  r1.xw = r2.zy * r1.xx;
  r0.xy = r1.xw * r2.xx + r0.xy;
  r1.x = dot(r2.yz, r2.yz);
  r1.x = sqrt(r1.x);
  r1.x = r1.z * 0.300000012 + r1.x;
  r0.w = r1.x * r0.w;
  r0.w = r0.w * r1.z;
  r0.w = Consts[15].w * r0.w;
  r0.w = saturate(r0.w * r2.x);
  r1.x = DepthTexture.Sample(DepthTexture_s, r0.xy).x;
  r1.x = r1.x * Consts[2].z + Consts[2].w;
  r1.x = 1 / r1.x;
  r2.xyz = BloomTexture.Sample(BloomTexture_s, r0.xy).xyz;
  r3.xyz = SecondaryBloomTexture.Sample(SecondaryBloomTexture_s, r0.xy).xyz;
  r4.xyz = SceneTexture.Sample(SceneTexture_s, r0.xy).xyz;
  r1.z = cmp(0 < Consts[0].x);
  if (r1.z != 0) {
    r1.zw = float2(-0.5,-0.5) + r0.xy;
    r5.xy = -Consts[0].xx * r1.zw + r0.xy;
    r5.x = BlurredSceneTexture.Sample(BlurredSceneTexture_s, r5.xy).x;
    r5.y = BlurredSceneTexture.Sample(BlurredSceneTexture_s, r0.xy).y;
    r1.zw = Consts[0].xx * r1.zw + r0.xy;
    r5.z = BlurredSceneTexture.Sample(BlurredSceneTexture_s, r1.zw).z;
  } else {
    r5.xyz = BlurredSceneTexture.Sample(BlurredSceneTexture_s, r0.xy).xyz;
  }
  r1.y = saturate(r1.y);
  r1.y = r1.y * r1.y;
  r1.y = r1.y * Consts[13].x + 1;
  r1.x = saturate(r1.x * Consts[4].x + -Consts[4].y);
  r1.x = r1.x / r1.y;
  r0.z = saturate(r1.x * Consts[0].w + r0.z);
  r0.z = -0.100000001 + r0.z;
  r0.z = saturate(16 * r0.z);
  r1.x = BokehFocusTexture.Sample(BokehFocusTexture_s, r0.xy).x;
  r1.x = saturate(16 * r1.x);
  r0.z = r1.x + r0.z;
  r0.w = 4 * r0.w;
  r0.w = min(1, r0.w);
  r0.z = r0.z + r0.w;
  r0.z = min(1, r0.z);
  r1.xyz = r5.xyz + -r4.xyz;
  r1.xyz = r0.zzz * r1.xyz + r4.xyz;
  r4.xyz = LensDirtTexture.Sample(LensDirtTexture_s, r0.xy).xyz;
  r4.xyz = r4.xyz * Consts[3].zzz + Consts[3].yyy;
  r3.xyz = r4.xyz * r3.xyz;
  r2.xyz = r2.xyz * Consts[3].xxx + r3.xyz;
  r1.xyz = r1.xyz * Consts[2].xxx + r2.xyz;
  r2.xyz = EdgeFadeTexture.Sample(EdgeFadeTexture_s, v1.xy).xyz;
  r2.xyz = float3(-1,-1,-1) + r2.xyz;
  r2.xyz = Consts[2].yyy * r2.xyz + float3(1,1,1);
  r1.xyz = r2.xyz * r1.xyz;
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
  r2.xy = Consts[11].xy * Consts[10].ww;
  r1.xyz = r0.xyz * r1.xyz + r2.xxx;
  r2.xzw = Consts[10].xxx * r0.xyz + Consts[10].yyy;
  r0.xyz = r0.xyz * r2.xzw + r2.yyy;
  r0.xyz = r1.xyz / r0.xyz;
  r0.w = Consts[11].x / Consts[11].y;
  r0.xyz = r0.xyz + -r0.www;
  r0.xyz = saturate(Consts[1].xyz * r0.xyz);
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