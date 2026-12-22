#pragma once
#include <DirectXMath.h>
#include "GameConfig.h"

class Input;
class AllyPool;

struct SummonerTuning
{
    float cooldown = GameConfig::Summon::Cooldown;
    float maxRange = GameConfig::Summon::MaxRange;
    int maxStock = GameConfig::Summon::MaxStock;
};

class Summoner
{
public:
    enum class Reject { None, Cooldown, LimitReached, TooFar, NotOnGround, OutOfStock };

    // ★ クリックしていなくても毎フレーム呼べる。GroundCircle の色を決めるのに使う
    Reject Test(const DirectX::XMFLOAT3& cursor, bool cursorValid,
        const DirectX::XMFLOAT3& playerPos, const AllyPool& allies) const;

    // @param mouseFree ImGui がマウスを掴んでいないか（!WantCaptureMouse）
    void Update(float deltaTime, const Input& input, bool mouseFree,
        const DirectX::XMFLOAT3& cursor, bool cursorValid,
        const DirectX::XMFLOAT3& playerPos, AllyPool& allies);

    // 1 = 使った直後、0 = 撃てる。カーソルの円の ringWidth に使う
    float CooldownRemaining() const;

    Reject LastReject() const { return _lastReject; }     // 直前のクリックが弾かれた理由

    SummonerTuning& Tuning() { return _tuning; }

    int Stock() const { return _stock; }
    void AddStock(int n) { _stock += n; }

    void Reset();
    void CarryOver(int survivors);   // ★ 次のステージ。場に残っていたアリを在庫に戻して配り足す

private:
    struct SummonerTuning _tuning;
    float _cooldown = 0.0f;
    Reject _lastReject = Reject::None;
    int _stock = _tuning.maxStock;
};