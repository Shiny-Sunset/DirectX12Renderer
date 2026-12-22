#include "GroundCircleShaderHeader.hlsli"

float4 GroundCirclePS(GroundCircleOutput input) : SV_TARGET
{
    const float r = length(input.uv);
	// ★ fwidth で縁のぼかし幅を決める
    //   固定値にすると、半径 0.6m の選択円と 6m の予兆で縁の太さが変わる
    //   fwidth(r) は「隣のピクセルとの r の差」なので、画面上で常に同じ太さになる
    const float aa = fwidth(r) * 1.5;
    
    if (r > 1.0)
        discard;

    const float inner = 1.0 - input.ringWidth; // ringWidth = 1 なら inner = 0 で塗りつぶし
    const float a = smoothstep(inner - aa, inner + aa, r)
              * smoothstep(1.0, 1.0 - aa, r);

    return float4(input.color.rgb, a * input.color.a);
}