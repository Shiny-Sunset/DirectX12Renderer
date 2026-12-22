#pragma once
#include <DirectXMath.h>

class GltfActor;

struct Target
{
    DirectX::XMFLOAT3 position;
    float radius;
    bool alive;
};

namespace UnitMotion
{
    void FaceTowards(float dirX, float dirZ, float deltaTime, GltfActor& actor, float turnSpeed);
}
