#include "Enemy.h"
#include "GltfActor.h"
#include "CharacterController.h"
#include "UnitMotion.h"
#include "GameConfig.h"
#include <algorithm>
#include <cmath>
#include <random>

Enemy::Enemy(GltfActor& actor, CharacterController& controller,
    const EnemyTuning& tuning, size_t slot)
    : _actor(actor), _controller(controller), _tuning(&tuning), _slot(slot)
{
    _actor.PlayAnimation("Idle", 0.0f);
}

void Enemy::Update(float deltaTime, const Target& player, const Target* allies, size_t count)
{
    _prevStateTime = _stateTime;
    _stateTime += deltaTime;
    _cooldown = std::max(0.0f, _cooldown - deltaTime);

    // -- プレイヤーまでの距離（水平方向のみ） --
    const auto& myPos = _actor.Position();
    const float dx = player.position.x - myPos.x;
    const float dz = player.position.z - myPos.z;
    const float dist = sqrtf(dx * dx + dz * dz);
    // 相手の表面までの距離。自分の半径も引いて「隙間」を測る
    _gap = dist - player.radius - _controller.Radius();

    switch (_state)
    {
    case State::Chase:
    {
        if (dist > 1e-4f)
            UnitMotion::FaceTowards(dx / dist, dz / dist, deltaTime, _actor, _tuning->turnSpeed);

        _irritation += _attachedCount * deltaTime;
        if (_cooldown <= 0.0f && FindAttackCenter(player, allies, count))
        {
            ChangeState(State::AreaAttack);
            break;
        }

        if (_gap > _tuning->stopDistance)
        {
            // 向かう方向
            float vx = dx / dist;
            float vz = dz / dist;

            _controller.SetMoveVelocity(vx * _tuning->chaseSpeed, vz * _tuning->chaseSpeed);
        }
        else
        {
            _controller.SetMoveVelocity(0.0f, 0.0f);
        }
        break;
    }

    case State::AreaAttack:
    {
        _controller.SetMoveVelocity(0.0f, 0.0f);

        if(_current->kind == GameConfig::Enemy::AttackKind::Area)
            _attackCenter = BodySphere().center;

        const float swingAt = _current->telegraphTime - _current->leadTime;
        assert(_current->leadTime < _current->telegraphTime && "構えの時間が無い");
        if (_prevStateTime < swingAt && _stateTime >= swingAt)
            _actor.PlayAnimation(_current->anim, 0.05f, false);
        // 振りが終わったら待機に戻す。クリップが短いと（hornet）硬直のあいだ固まって見える。
        if (_stateTime > swingAt && _actor.IsAnimationFinished())
            _actor.PlayAnimation("Idle", 0.15f);
        // 予兆（telegraphTime）→ 判定（またいだ 1 フレーム）→ 硬直（recoverTime）
        if (_stateTime >= _current->telegraphTime + _tuning->recoverTime)
        {
            _cooldown = _tuning->areaCooldown;
            ChangeState(State::Chase);
        }
        break;
    }

    case State::Damaged:
    {
        if (_stateTime >= _tuning->damagedTime)
        {
            _controller.SetMoveVelocity(0.0f, 0.0f);
            ChangeState(State::Chase);
        }
        break;
    }

    case State::Dead:
    {
        _controller.SetMoveVelocity(0.0f, 0.0f);
        if (_stateTime > 1.0f) _actor.SetVisible(false);
        break;
    }
    default:
        break;
    }
    
}

// HP を減らすところまで。二重ヒットと死亡はここで面倒を見る
// @return 生きている（＝弾きや硬直などの追加の反応をしてよい）
bool Enemy::ApplyDamage(int amount, unsigned int attackId)
{
    if (_state == State::Dead) return false;
    if (attackId == _lastHitAttackId) return false;   // 同じ振りで既に当たっている
    _lastHitAttackId = attackId;

    _hp -= amount;

    if (_hp <= 0)
    {
        ChangeState(State::Dead);
        return false;
    }
    return true;
}

void Enemy::TakeDamage(int amount, unsigned int attackId, float fromX, float fromZ)
{
    if (!ApplyDamage(amount, attackId)) return;
    // ★ 攻撃の最中だけ、のけぞりと弾きを無視する。
    //   Chase 中はのけぞる（＝プレイヤーに手応えが返る）ので、全部無視はしない
    if (_tuning->uninterruptible && _state == State::AreaAttack) return;

    // 攻撃者から離れる向きへ弾く
    const auto& p = _actor.Position();
    const float dx = p.x - fromX;
    const float dz = p.z - fromZ;
    const float len = sqrtf(dx * dx + dz * dz);
    if (len > 1e-4f)
        _controller.SetMoveVelocity(dx / len * _tuning->knockbackSpeed,
            dz / len * _tuning->knockbackSpeed);

    ChangeState(State::Damaged);
}

void Enemy::TakeAttachDamage(int amount, unsigned int attackId)
{
    ApplyDamage(amount, attackId);   // HP を減らすだけ
}

Sphere Enemy::BodySphere() const
{
    return _controller.BodySphere();
}

Sphere Enemy::AreaSphere() const { return { _attackCenter, _current->radius }; }

bool Enemy::IsAreaActive() const
{
    if (_state != State::AreaAttack) return false;
    // ★ 前フレームは予兆中、今フレームは予兆を過ぎた ＝ またいだ 1 フレームだけ
    return _prevStateTime < _current->telegraphTime
        && _stateTime >= _current->telegraphTime;
}

bool Enemy::HasTelegraph() const
{
    return _state == State::AreaAttack && _stateTime < _current->telegraphTime;
}

float Enemy::TelegraphRate() const
{
    return  std::min(1.0f, _stateTime / _current->telegraphTime);
}

float Enemy::AreaRadius() const
{
    return _current->radius;
}

void Enemy::Reset(const DirectX::XMFLOAT3& pos, unsigned int baseSeed)
{
    _hp = _tuning->maxHp;
    _current = &_tuning->main;
    _cooldown = 0.0f;
    _lastHitAttackId = 0;
    _state = State::Chase;      // ChangeState だと同じ状態のとき何もしないので直接代入する
    _stateTime = 0.0f;
    _prevStateTime = 0.0f;
    _rng.seed(baseSeed + static_cast<unsigned int>(_slot) * 7919u);
    _irritation = 0.0f;
    _shakeLimit = std::uniform_real_distribution<float>(
        _tuning->shakeLimitMin, _tuning->shakeLimitMax)(_rng);

    _actor.SetPosition(pos);
    _actor.SetRotationY(0.0f);
    _actor.SetVisible(true);
    _actor.PlayAnimation(_tuning->moveAnim, 0.0f);

    _controller.Reset();
}

void Enemy::ChangeState(State next)
{
    if (_state == next) return;   // 同じ状態なら何もしない

    _state = next;
    _stateTime = 0.0f;
    _prevStateTime = 0.0f;

    // 死んだら当たり判定から外れる（見えない壁として残らないように）
    if (_state == State::Dead)
    {
        _controller.SetCollisionEnabled(false);
    }

    if (next == State::AreaAttack)
    {
        _irritation = 0.0f;
        // ★ 溢れる量を毎回引き直す。平均は読めるが、次の 1 回は読めない
        _shakeLimit = std::uniform_real_distribution<float>(
            _tuning->shakeLimitMin, _tuning->shakeLimitMax)(_rng);
        // ★ スロットごとに別の番号空間を使う
        //   混ざると、2 体の範囲攻撃が同じフレームに重なったとき
        //   2 体目のぶんが「同じ振り」として捨てられる
        ++_hitCount;
        _attackId = static_cast<unsigned int>(_slot) * 1000000u + _hitCount;
    }

    // 状態に応じたアニメーションは、ここだけで切り替える
    switch (_state)
    {
    case State::Chase:
        _actor.PlayAnimation(_tuning->moveAnim);
        break;

    case State::AreaAttack:
        _actor.PlayAnimation(_tuning->windupAnim, 0.15f, _tuning->windupLoop);
        break;

    case State::Damaged:
        _actor.PlayAnimation("Damaged", 0.05f, false);
        break;

    case State::Dead:
        _actor.PlayAnimation("Dead", 0.2f, false);
        break;
    default:
        break;
    }
}

const char* Enemy::StateName() const
{
    switch (_state)
    {
    case State::Chase:   return "Chase";
    case State::AreaAttack:  return "AreaAttack";
    case State::Damaged: return "Damaged";
    case State::Dead:    return "Dead";
    }
    return "Unknown";
}

bool Enemy::FindAttackCenter(const Target& player, const Target* allies, size_t count)
{
    // ★★ 近接を持っていて、懐に相手がいるなら噛みつきを選ぶ。
    //   遠投の死角（shellMinRange より内側）を埋めるのが目的
    if (_tuning->biteRange > 0.0f && FindNearest(player, allies, count, _tuning->biteRange))
    {
        _current = &_tuning->bite;
        _attackCenter = BodySphere().center;
        return true;   // _attackCenter は FindNearest が入れない（下記）
    }

    _current = &_tuning->main;
    switch (_tuning->main.kind)
    {
    case GameConfig::Enemy::AttackKind::Area:
    {
        // いままでどおり。プレイヤーが踏み込むか、いらだちが溢れたら自分の足元を叩く
        const bool playerClose = _gap < _tuning->areaRange;
        const bool shakeOff = _irritation >= _shakeLimit;
        if (!playerClose && !shakeOff) return false;
        _attackCenter = BodySphere().center;
        return true;
    }

    case GameConfig::Enemy::AttackKind::Shell:
        return FindCluster(player, allies, count);
    }
    return false;
}

bool Enemy::FindCluster(const Target& player, const Target* allies, size_t count)
{
    const auto& myPos = _actor.Position();
    const float r2 = _tuning->main.radius * _tuning->main.radius;

    int best = -1;
    int bestCount = 0;

    for (size_t i = 0; i < count; ++i)
    {
        if (!allies[i].alive) continue;
        float dx = allies[i].position.x - myPos.x;
        float dz = allies[i].position.z - myPos.z;
        // ★ 射程の内側かつ、自分から十分離れていること
        const float d = sqrtf(dx * dx + dz * dz);
        if (d > _tuning->shellRange || d < _tuning->shellMinRange) continue;

        // この味方を中心にしたら、何体が円に入るか
        int n = 0;
        for (size_t j = 0; j < count; ++j)
        {
            if (!allies[j].alive) continue;
            dx = allies[j].position.x - allies[i].position.x;
            dz = allies[j].position.z - allies[i].position.z;
            if (dx * dx + dz * dz <= r2) ++n;
        }
        if (n > bestCount) { bestCount = n; best = static_cast<int>(i); }
    }
    if (best >= 0) { _attackCenter = allies[best].position; return true; }

    // ★ 味方が 1 体もいない（または全部射程外）ならプレイヤーを狙う
    //   これが無いと「味方を全部待機させて遠くに置けば Spitter は無害」になる
    const float dx = player.position.x - myPos.x;
    const float dz = player.position.z - myPos.z;
    const float dp = sqrtf(dx * dx + dz * dz);
    if (dp <= _tuning->shellRange && dp >= _tuning->shellMinRange)
    {
        _attackCenter = player.position;
        return true;
    }
    return false;
}

// 一番近い相手が range 以内にいるか（位置は使わない。噛むのは自分の周り）
bool Enemy::FindNearest(const Target& player, const Target* allies, size_t count, float range) const
{
    const auto& myPos = _actor.Position();
    const float r2 = range * range;

    auto within = [&](const DirectX::XMFLOAT3& p) {
        const float dx = p.x - myPos.x, dz = p.z - myPos.z;
        return dx * dx + dz * dz <= r2;
        };

    if (player.alive && within(player.position)) return true;
    for (size_t i = 0; i < count; ++i)
        if (allies[i].alive && within(allies[i].position)) return true;
    return false;
}