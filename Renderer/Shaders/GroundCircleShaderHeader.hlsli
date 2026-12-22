cbuffer SceneBuffer : register(b0)
{
    matrix view;
    matrix viewProj;
    matrix lightCamera[3];
    float3 eye;
    float _pad0;
    float3 lightVec;
    float shadowMapTexel; // 1 / 2048（全カスケード共通）
    float4 cascadeRadius; // x, y = 分割距離（ビュー空間 Z）
    float4 cascadeNormalOffset; // x, y, z = 押し出し量（m）
    float4 shadowCenter;
    float lightRange;
    float time;
    float2 _pad1;
};

struct GroundCircleOutput
{
    float4 svpos : SV_POSITION;
    float2 uv : TEXCOORD;
    float4 color : COLOR;
    float ringWidth : TEXCOORD1;
};

struct Circle
{
    float4 posRadius;
    float4 color;
    float ringWidth;
    float3 _pad;
};

StructuredBuffer<Circle> g_circles : register(t0);