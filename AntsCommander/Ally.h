#pragma once
#include <DirectXMath.h>
#include "Collision.h"
#include "GameConfig.h"
#include "UnitMotion.h"

class GltfActor;
class CharacterController;

struct AllyTuning
{
    int maxHp = GameConfig::Ally::MaxHP;
    float attackInterval = GameConfig::Ally::AttackInterval;
    float detectRange = GameConfig::Ally::DetectRange;
    float leashRange = GameConfig::Ally::LeashRange;
    float moveSpeed = GameConfig::Ally::MoveSpeed;
    float turnSpeed = GameConfig::Ally::TurnSpeed;
    float arriveDistance = GameConfig::Ally::ArriveDistance;
};

class Ally
{
public:
    enum class State { Hold, Seek, Attach, Ordered, Standby, Dead };

    Ally(GltfActor& actor, CharacterController& controller, const AllyTuning& tuning, const size_t slot);

    // @param targets 狙う相手。手順 4 はプレイヤー 1 体、手順 5 から敵のプール
    void Update(float deltaTime, const Target* targets, size_t count);

    void Order(const DirectX::XMFLOAT3& dest);   // _home を引っ越す
    void TakeDamage(int amount, unsigned int attackId);
    void Reset(const DirectX::XMFLOAT3& pos);    // _home = pos

    State CurrentState() const { return _state; }
    bool IsDead() const { return _state == State::Dead; }
    const DirectX::XMFLOAT3& Home() const { return _home; }   // ★ デバッグ描画に使う
    int TargetIndex() const { return _targetIndex; }
    void ToggleStandby();
    bool IsStandby() const { return _state == State::Standby; }

    unsigned int AttackId() const { return _attackId; }
    bool IsAttached() const { return _state == State::Attach; };

    // -- 当たり判定 --
    Sphere BodySphere() const;     // 自分の体

    bool ConsumeAttachHit();

private:
    void ChangeState(State next);
    int FindTarget(const Target* targets, size_t count) const;   // ★ _home から測る
    void WalkTo(const DirectX::XMFLOAT3& dest, float deltaTime);

    GltfActor& _actor;
    CharacterController& _controller;

    const AllyTuning& _tuning;

    State _state = State::Hold;
    float _stateTime = 0.0f;
    size_t _slot = 0;
    int _hp = _tuning.maxHp;
    int _targetIndex = -1;
    DirectX::XMFLOAT3 _home = {};      // ★ 持ち場。召喚位置、または最後に指示された位置
    float _damageTimer = 0.0f;         // 手順 5
    unsigned int _attackId = 0;
    unsigned int _lastHitAttackId = 0; // 手順 5
    unsigned int _hitCount = 0;
};