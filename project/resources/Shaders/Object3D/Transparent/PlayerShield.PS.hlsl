#define main ShadePlayerShield
#include "../PlayerShield/Render.PS.hlsl"
#undef main
#include "ObjectFog.hlsli"

float4 main(ShieldVertexOutput input, bool isFrontFace : SV_IsFrontFace) : SV_Target0
{
    // 展開中の六角模様と破壊時のヒビを描いた後、透過フォグを適用する。
    return ApplyObjectFog(ShadePlayerShield(input, isFrontFace), input.worldPosition);
}
