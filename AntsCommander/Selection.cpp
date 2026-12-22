#include "Selection.h"
#include "AllyPool.h"
#include "GameConfig.h"
#include "Input.h"
#include <DirectXMath.h>
#include <vector>
#include <algorithm>
#include <cmath>
#include <iterator>

void Selection::Update(const Input& input, bool uiFree,
    const DirectX::XMFLOAT3& cursor, bool cursorValid, AllyPool& allies)
{
    // ★ 3 段階に離散化する。無段階だと「前はどれくらいだったか」が分からなくなり、
    //   同じ数を拾いたいときに毎回探し直すことになる
    if (input.IsPressed(VK_SHIFT) && input.WheelDelta() != 0 && uiFree)
    {
        _radiusStep += (input.WheelDelta() > 0) ? 1 : -1;
        _radiusStep = std::clamp(_radiusStep, 0, GameConfig::Selection::RadiiCount - 1);
        _radius = GameConfig::Selection::Radii[_radiusStep];
    }

    if (input.IsTriggered(VK_RBUTTON) && uiFree)
    {
        _active = true;
        _picked.clear();
    }

    if (!_active) return;

    if (input.IsPressed(VK_RBUTTON))
    {
        if (!cursorValid) return;     // 地面から外れている間は溜めない
        _center = cursor;

        // 円の中の生きている味方を溜める
        for (size_t i = 0; i < allies.Size(); ++i)
        {
            if (InCircle(allies, i, _center) && !IsPicked(i))
                _picked.push_back(i);
        }
        return;
    }

    if (input.IsReleased(VK_RBUTTON))
    {
        // ★ 離した瞬間に地面を指していなければ、指示を出さずに捨てる
        //   最後に有効だった座標へ送ると「見ていない場所へ群れが動く」になる
        if (cursorValid)
        {
            for (size_t k = 0; k < _picked.size(); ++k)
            {
                const size_t slot = _picked[k];
                if (!allies.IsActive(slot) || allies.At(slot)->IsDead()) continue;

                const float ang = static_cast<float>(k) * 2.39996f;   // 黄金角
                const float r = GameConfig::Selection::Spacing * sqrtf(static_cast<float>(k) + 0.5f);
                //   外に出すと到着できず、Ordered のまま（＝索敵しないまま）端に押し付けられ続ける
                const float lim = GameConfig::Character::Radius;
                const float dx2 = std::clamp(cursor.x + cosf(ang) * r,
                    -GameConfig::Stage::HalfWidth + lim, GameConfig::Stage::HalfWidth - lim);
                const float dz2 = std::clamp(cursor.z + sinf(ang) * r,
                    -GameConfig::Stage::HalfDepth + lim, GameConfig::Stage::HalfDepth - lim);
                allies.At(slot)->Order({ dx2, 0.0f, dz2 });
            }
        }
        _active = false;
        _picked.clear();
    }
}

bool Selection::IsPicked(size_t slot) const
{
    return std::find(_picked.begin(), _picked.end(), slot) != _picked.end();
}

void Selection::ToggleStandbyInCircle(AllyPool& allies,
    const DirectX::XMFLOAT3& cursor, bool cursorValid)
{
    if (!cursorValid) return;

    // ★ 2 周する。1 体ずつ反転させると、混ざった群れが何度押しても揃わない
    //   「全部待機にする」か「全部解除する」かを先に決める
    bool toStandby = false;
    for (size_t i = 0; i < allies.Size(); ++i)
    {
        if (!InCircle(allies, i, cursor)) continue;
        if (!allies.At(i)->IsStandby()) { toStandby = true; break; }
    }

    for (size_t i = 0; i < allies.Size(); ++i)
    {
        if (!InCircle(allies, i, cursor)) continue;
        if (allies.At(i)->IsStandby() == toStandby) continue;   // すでに目的の状態
        allies.At(i)->ToggleStandby();
    }
}

// ★ 「円の中の生きている味方か」。Update の中のなぞり判定とまったく同じ条件にする
//   ずれると「なぞれるのに Q が効かない味方」ができる
bool Selection::InCircle(const AllyPool& allies, size_t i, const DirectX::XMFLOAT3& center) const
{
    if (!allies.IsActive(i) || allies.At(i)->IsDead()) return false;
    // ★ なぞるのは「見えている体」なので、現在位置で測る（_home ではない）
    const auto& p = allies.At(i)->BodySphere().center;
    const float dx = p.x - center.x;
    const float dz = p.z - center.z;
    return dx * dx + dz * dz <= _radius * _radius;
}