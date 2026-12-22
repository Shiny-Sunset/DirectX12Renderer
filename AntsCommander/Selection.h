#pragma once
#include "GameConfig.h"
#include <DirectXMath.h>
#include <vector>

class Input;
class AllyPool;

class Selection
{
public:
    // 押している間だけ状態を持ち、離したフレームで指示を出して空にする
    // @param uiFree ImGui がマウスを掴んでいないか（!WantCaptureMouse）
    void Update(const Input& input, bool uiFree,
        const DirectX::XMFLOAT3& cursor, bool cursorValid, AllyPool& allies);

    bool IsActive() const { return _active; }
    const DirectX::XMFLOAT3& Center() const { return _center; }
    float Radius() const { return _radius; }
    size_t PickedCount() const { return _picked.size(); }

    // 選択されているか（味方の足元に輪を描くため）
    bool IsPicked(size_t slot) const;
    void ToggleStandbyInCircle(AllyPool& allies, const DirectX::XMFLOAT3& cursor, bool cursorValid);

    void Reset() { _active = false; _picked.clear(); }

    float& RadiusRef() { return _radius; }   // デバッグ UI のスライダー用

private:
    // ★ 「円の中の生きている味方か」。Update の中のなぞり判定とまったく同じ条件にする
    //   ずれると「なぞれるのに Q が効かない味方」ができる
    bool InCircle(const AllyPool& allies, size_t i, const DirectX::XMFLOAT3& center) const;
    bool _active = false;
    DirectX::XMFLOAT3 _center = {};
    int   _radiusStep = GameConfig::Selection::DefaultStep;
    float _radius = GameConfig::Selection::Radii[_radiusStep];
    std::vector<size_t> _picked;
};