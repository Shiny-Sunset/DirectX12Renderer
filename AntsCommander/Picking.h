#pragma once
#include <DirectXMath.h>

// 画面の座標から、y = planeY の水平面との交点を求める
//
// 固定カメラなので、これ 1 つで 2 つのことができる
//   ・カーソルが地面のどこを指しているか（召喚と選択）
//   ・画面の 4 隅を落として、ステージの寸法を出す
//
// @param screenX, screenY クライアント座標（Input::MousePos() の値）
// @param width, height    クライアントの大きさ（Dx12Wrapper::WindowWidth/Height）
// @param viewProj         Dx12Wrapper::ViewProj()
// @param planeY           交わらせる平面の高さ。地面なら 0
// @param out              交点（成功したときだけ書く）
// @return 平面と交わらないとき false。画面外を指しているかどうかは見ない
bool ScreenToGroundPlane(float screenX, float screenY, int width, int height,
    const DirectX::XMMATRIX& viewProj, float planeY,
    DirectX::XMFLOAT3& out);