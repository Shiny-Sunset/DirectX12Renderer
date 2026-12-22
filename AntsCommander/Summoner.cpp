#include "Summoner.h"
#include "AllyPool.h"
#include "Input.h"
#include "GameConfig.h"
#include <cassert>
#include <cmath>

Summoner::Reject Summoner::Test(const DirectX::XMFLOAT3& cursor, bool cursorValid,
    const DirectX::XMFLOAT3& playerPos, const AllyPool& allies) const
{
    if (!cursorValid || std::fabs(cursor.x) > GameConfig::Stage::HalfWidth || fabs(cursor.z) > GameConfig::Stage::HalfDepth) return Reject::NotOnGround;

    if (_stock <= 0) return Reject::OutOfStock;

    if (allies.ActiveCount() >= allies.ActiveLimit()) return Reject::LimitReached;

    // ★ XZ だけで測る。3 次元で測ると、プレイヤーがジャンプした瞬間に
    //   足元に出せるはずの位置まで「遠い」と判定される
    const float dx = cursor.x - playerPos.x;
    const float dz = cursor.z - playerPos.z;
    if (dx * dx + dz * dz > _tuning.maxRange * _tuning.maxRange) return Reject::TooFar;

    if (_cooldown > 0.0f) return Reject::Cooldown;

    return Reject::None;
}

void Summoner::Update(float deltaTime, const Input& input, bool mouseFree,
    const DirectX::XMFLOAT3& cursor, bool cursorValid,
    const DirectX::XMFLOAT3& playerPos, AllyPool& allies)
{
    if (_cooldown > 0.0f)
    {
        _cooldown -= deltaTime;
        if (_cooldown < 0.0f) _cooldown = 0.0f;
    }

    if (!mouseFree) return;
    if (!input.IsTriggered(VK_LBUTTON)) return;

    _lastReject = Test(cursor, cursorValid, playerPos, allies);

    // ★ 弾かれたときはクールダウンを始めない
    //   始めると、範囲外を連打しているだけで撃てない時間が延び続ける
    if (_lastReject != Reject::None) return;

    if (!allies.Spawn(cursor))
    {
        // Test を通ったのに失敗した = ActiveLimit と Capacity の計算が食い違っている
        assert(false && "Summoner: Test は通ったのに Spawn に失敗した");
        return;
    }

    _cooldown = _tuning.cooldown;
    --_stock;
}

float Summoner::CooldownRemaining() const
{
    if (_tuning.cooldown <= 0.0f) return 0.0f;   // 0 を入れて遊ぶことがある
    return _cooldown / _tuning.cooldown;
}

void Summoner::Reset()
{
    _cooldown = 0.0f;
    _stock = _tuning.maxStock;
}

void Summoner::CarryOver(int survivors)
{
    _cooldown = 0.0f;
    _stock += survivors;
}