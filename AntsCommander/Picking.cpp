#include "Picking.h"

bool ScreenToGroundPlane(float screenX, float screenY, int width, int height,
    const DirectX::XMMATRIX& viewProj, float planeY,
    DirectX::XMFLOAT3& out)
{
    if (width <= 0 || height <= 0) return false;

    // クライアント座標 → NDC
    float ndcX = (screenX / width) * 2 - 1;
    float ndcY = -((screenY / height) * 2 - 1);

    const DirectX::XMMATRIX invViewProj = DirectX::XMMatrixInverse(nullptr, viewProj);

    // 近面と遠面の 2 点をワールドへ戻す
    // ndcZ = 0 が近クリップ面、1 が遠クリップ面（Direct3D の深度は 0〜1）
    auto Unproject = [&](float ndcZ) {
        DirectX::XMVECTOR v = XMVector4Transform(DirectX::XMVectorSet(ndcX, ndcY, ndcZ, 1.0f), invViewProj);
        // 同次座標なので w で割って w = 1 に戻す。これを忘れると画面の端ほどずれる
        return DirectX::XMVectorScale(v, 1.0f / DirectX::XMVectorGetW(v));
    };

    const DirectX::XMVECTOR nearPos = Unproject(0.0f);
    const DirectX::XMVECTOR farPos = Unproject(1.0f);

    // 直線と y = planeY 平面の交点
    // P(t) = nearPos + (farPos - nearPos) * t の y が planeY になる t を解く
    const DirectX::XMVECTOR dir = DirectX::XMVectorSubtract(farPos, nearPos);
    const float dirY = DirectX::XMVectorGetY(dir);

    // 視線が平面と平行（カメラが真横を向いている）。固定カメラでは起きない
    if (fabsf(dirY) < 1.0e-6f) return false;

    const float t = (planeY - DirectX::XMVectorGetY(nearPos)) / dirY;

    // カメラの後ろで交わっている。上を向いているときなど
    if (t < 0.0f) return false;

    XMStoreFloat3(&out, DirectX::XMVectorAdd(nearPos, DirectX::XMVectorScale(dir, t)));
    return true;

}