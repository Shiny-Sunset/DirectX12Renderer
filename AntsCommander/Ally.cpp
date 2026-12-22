#include <algorithm>
#include <cmath>
#include "Ally.h"
#include "UnitMotion.h"
#include "GltfActor.h"
#include "CharacterController.h"
#include "GameConfig.h"

Ally::Ally(GltfActor& actor, CharacterController& controller, const AllyTuning& tuning, const size_t slot)
    : _actor(actor), _controller(controller), _tuning(tuning), _slot(slot)
{
	_actor.PlayAnimation("Idle", 0.0f);
}

void Ally::Update(float deltaTime, const Target* targets, size_t count)
{
    _stateTime += deltaTime;

    const auto& myPos = _actor.Position();
    const float hdx = _home.x - myPos.x;
    const float hdz = _home.z - myPos.z;
    const float homeDist = sqrtf(hdx * hdx + hdz * hdz);


    switch (_state)
    {
    case State::Hold:
    {
        _targetIndex = FindTarget(targets, count);
        if (_targetIndex >= 0) { ChangeState(State::Seek); break; }

        if (homeDist > _tuning.arriveDistance) WalkTo(_home, deltaTime);
        else _controller.SetMoveVelocity(0.0f, 0.0f);
        break;
    }

    case State::Seek:
    {
        _targetIndex = FindTarget(targets, count);
        if (_targetIndex < 0) { ChangeState(State::Hold); break; }

        const Target& t = targets[_targetIndex];
        const auto& p = _actor.Position();
        const float dx = t.position.x - p.x;
        const float dz = t.position.z - p.z;
        // 相手の表面までの隙間。索敵は _home から測るが、接触は現在位置から測る
        const float gap = sqrtf(dx * dx + dz * dz) - t.radius - _controller.Radius();
        if (gap <= 0.0f) { ChangeState(State::Attach); break; }

        WalkTo(t.position, deltaTime);
        break;
    }

    case State::Attach:
    {
        if (_targetIndex < 0 || !targets[_targetIndex].alive)
        {
            _targetIndex = -1;
            ChangeState(State::Hold);   // ★ 持ち場へ帰る
            break;
        }
        _damageTimer += deltaTime;
        const Target& t = targets[_targetIndex];
        // ★ 自分の添字で角度をずらす。全員が同じ点に乗ると 1 体にしか見えない
        const float ang = static_cast<float>(_slot) * 2.39996f;   // 黄金角
        const float r = t.radius + _controller.Radius();
        _actor.SetPosition({ t.position.x + cosf(ang) * r, 0.0f, t.position.z + sinf(ang) * r });
        UnitMotion::FaceTowards(-cosf(ang), -sinf(ang), deltaTime, _actor, _tuning.turnSpeed * 3.0f);
        _controller.SetMoveVelocity(0.0f, 0.0f);
        break;
    }

    case State::Ordered:
    {
        if (homeDist <= _tuning.arriveDistance || _stateTime > 8.0f) { ChangeState(State::Hold); break; }
        WalkTo(_home, deltaTime);
        break;
    }

    case State::Standby:
    {
        // ★ 索敵しない。FindTarget を呼ばないことが待機の中身そのもの
        _controller.SetMoveVelocity(0.0f, 0.0f);   // ★ 毎フレーム呼ぶ（呼ばないと前の速度が残る）
        break;
    }

    case State::Dead:
    {
        _controller.SetMoveVelocity(0.0f, 0.0f);
        if (_stateTime > 1.0f) _actor.SetVisible(false);
        break;
    }

    default: break;
    }
}

void Ally::ChangeState(State next)
{
    if (_state == next) return;   // 同じ状態なら何もしない

    const State prev = _state;
    _state = next;
    _stateTime = 0.0f;

    // 取り付き中は体を判定から外す（位置を毎フレーム上書きするので押し戻しと喧嘩する）
    if (next == State::Attach || next == State::Dead) _controller.SetCollisionEnabled(false);
    else if (prev == State::Attach)                   _controller.SetCollisionEnabled(true);

    // 死んだら当たり判定から外れる（見えない壁として残らないように）
    if (_state == State::Dead)
    {
        _controller.SetCollisionEnabled(false);
    }

    // 状態に応じたアニメーションは、ここだけで切り替える
    switch (_state)
    {
    case State::Hold:    _actor.PlayAnimation("Idle"); break;
    case State::Seek:   _actor.PlayAnimation("Walk"); break;
    case State::Ordered: _actor.PlayAnimation("Walk", 0.05f); break;
    case State::Standby: _actor.PlayAnimation("Idle"); break;
    case State::Dead:    _actor.PlayAnimation("Dead", 0.2f, false); break;
    default: break;
    }
}

void Ally::Order(const DirectX::XMFLOAT3& dest)
{
    _home = dest;
    ChangeState(State::Ordered);
}

void Ally::WalkTo(const DirectX::XMFLOAT3& dest, float deltaTime)
{
    const auto& myPos = _actor.Position();
    const float dx = dest.x - myPos.x;
    const float dz = dest.z - myPos.z;
    const float dist = sqrtf(dx * dx + dz * dz);

    if (dist > 1e-4f)
    {
        UnitMotion::FaceTowards(dx / dist, dz / dist, deltaTime, _actor, _tuning.turnSpeed);
    }

    float vx = dx / dist;
    float vz = dz / dist;

    _controller.SetMoveVelocity(vx * _tuning.moveSpeed, vz * _tuning.moveSpeed);
}

void Ally::TakeDamage(int amount, unsigned int attackId)
{
    if (_state == State::Dead) return;
    if (attackId == _lastHitAttackId) return;
    _lastHitAttackId = attackId;

    _hp -= amount;

    if (_hp <= 0)
    {
        ChangeState(State::Dead);
    }
}

void Ally::Reset(const DirectX::XMFLOAT3& pos)
{
    _hp = _tuning.maxHp;
    _lastHitAttackId = 0;
    _state = State::Hold;
    _stateTime = 0.0f;
    _damageTimer = 0.0f;
    _targetIndex = -1;
    _home = pos;

    _actor.SetPosition(pos);
    _actor.SetRotationY(0.0f);
    _actor.SetVisible(true);
    _actor.PlayAnimation("Idle", 0.0f);

    _controller.Reset();
}

Sphere Ally::BodySphere() const { return _controller.BodySphere(); }

// 持ち場から狙える相手を探す。見つからなければ -1
// ★ 距離は必ず _home から測る。味方の現在位置から測ると、追いかけている間
//   ずっと範囲内に収まり続け、離脱条件が永久に成立しない
int Ally::FindTarget(const Target* targets, size_t count) const
{
    // 追跡中かどうかで半径を変える（ヒステリシス）
    // 同じ値だと、境界ちょうどの相手で毎フレーム Hold ↔ Seek を往復して足が震える
    const bool chasing = (_state == State::Seek);
    const float range = chasing ? _tuning.leashRange : _tuning.detectRange;

    int best = -1;
    float bestSq = range * range;

    for (size_t i = 0; i < count; ++i)
    {
        if (!targets[i].alive) continue;

        const float dx = targets[i].position.x - _home.x;
        const float dz = targets[i].position.z - _home.z;
        const float d2 = dx * dx + dz * dz;
        if (d2 > bestSq) continue;

        bestSq = d2;
        best = static_cast<int>(i);
    }
    return best;
}

bool Ally::ConsumeAttachHit()
{
    if (_state != State::Attach) return false;
    if (_damageTimer < _tuning.attackInterval) return false;
    _damageTimer = 0.0f;

    // ★ スロットごとに別の番号空間を使う
    //   混ざると、同じ敵に取り付いた 2 体目以降が「同じ振り」として捨てられる
    ++_hitCount;
    _attackId = static_cast<unsigned int>(_slot) * 1000000u + _hitCount;
    return true;
}

void Ally::ToggleStandby()
{
    // Attach 中に待機させない
    if (_state == State::Dead || _state == State::Attach) return;

    if (_state == State::Standby)
    {
        // ★ 解除したら Hold に戻す。その場を新しい持ち場にする
        //   _home を更新しないと、解除した瞬間に元の持ち場へ歩いて帰る
        _home = _actor.Position();
        ChangeState(State::Hold);
    }
    else
    {
        _home = _actor.Position();   // 待機した場所が持ち場になる
        ChangeState(State::Standby);
    }
}