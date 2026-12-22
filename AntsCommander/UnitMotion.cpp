#include <algorithm>
#include "UnitMotion.h"
#include "GltfActor.h"
void UnitMotion::FaceTowards(float dirX, float dirZ, float deltaTime, GltfActor& actor, float TurnSpeed)
{
    const float targetYaw = atan2f(dirX, dirZ);
    const float diff = DirectX::XMScalarModAngle(targetYaw - actor.RotationY());
    actor.SetRotationY(actor.RotationY() + diff * std::min(1.0f, TurnSpeed * deltaTime));
}