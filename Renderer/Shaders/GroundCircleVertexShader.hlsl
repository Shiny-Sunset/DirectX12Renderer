#include "GroundCircleShaderHeader.hlsli"

GroundCircleOutput GroundCircleVS(float2 corner : POSITION, uint id : SV_InstanceID)
{
    const Circle c = g_circles[id];

    float3 world = c.posRadius.xyz + float3(corner.x, 0.0, corner.y) * c.posRadius.w;
    world.y += 0.02; // 地面と同じ高さだと Z ファイティングでチラつく

    GroundCircleOutput o;
    o.svpos = mul(viewProj, float4(world, 1.0));
    o.uv = corner; // そのまま中心からの座標として使う
    o.color = c.color;
    o.ringWidth = c.ringWidth;
    return o;
}