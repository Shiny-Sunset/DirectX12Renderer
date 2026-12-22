#pragma once
#include <DirectXMath.h>
#include <random>
#include "Collision.h"
#include "GameConfig.h"
#include "UnitMotion.h"

class GltfActor;
class CharacterController;

enum class EnemyKind
{
    Brute,      // 近づいて、自分の足元を叩く
    Spitter,    // 近づかず、離れた場所に撃つ
    Boss,

    Count,      // ★ 種類の数。末尾に置くと、種類を足したとき自動で増える
};

constexpr size_t EnemyKindCount = static_cast<size_t>(EnemyKind::Count);

struct AttackProfile
{
    GameConfig::Enemy::AttackKind kind = GameConfig::Enemy::AttackKind::Area;
    float radius = GameConfig::Enemy::AreaRadius;      // 判定＝予兆の円の半径
    float telegraphTime = GameConfig::Enemy::TelegraphTime;
    float leadTime = GameConfig::Enemy::AttackLeadTime;  // 振りかぶってから当たるまで
    const char* anim = "Attack";
};

struct EnemyTuning
{
    int maxHp = GameConfig::Enemy::MaxHP;
    float chaseSpeed = GameConfig::Enemy::ChaseSpeed;
    float turnSpeed = GameConfig::Enemy::TurnSpeed;
    float stopDistance = GameConfig::Enemy::StopDistance;
    const char* moveAnim = "Walk";
    const char* windupAnim = "Idle";   // ★ 予兆の前半。mantis は "Threat"
    bool windupLoop = true;

    float shakeLimitMin = GameConfig::Enemy::ShakeLimitMin;
    float shakeLimitMax = GameConfig::Enemy::ShakeLimitMax;
    float areaRange = GameConfig::Enemy::AreaRange;
    AttackProfile main; // メイン攻撃
    AttackProfile bite;
    float biteRange = 0.0f; // 相手がこれより近ければ bite を選ぶ
    float recoverTime = GameConfig::Enemy::RecoverTime;
    float areaCooldown = GameConfig::Enemy::AreaCooldown;
    float damagedTime = GameConfig::Enemy::DamagedTime;
    float knockbackSpeed = GameConfig::Enemy::KnockbackSpeed;

    float bodyScale = GameConfig::Enemy::BodyScale;
    float shellRange = 0.0f;
    float shellMinRange = 0.0f;

    bool uninterruptible = false;
};

inline EnemyTuning MakeSpitterTuning()
{
    EnemyTuning t{};
    t.main.kind = GameConfig::Enemy::AttackKind::Shell;
    t.maxHp = GameConfig::Enemy::Spitter::MaxHP;
    t.chaseSpeed = GameConfig::Enemy::Spitter::ChaseSpeed;
    t.stopDistance = GameConfig::Enemy::Spitter::StopDistance;
    t.moveAnim = "Fly";
    t.bodyScale = GameConfig::Enemy::Spitter::BodyScale;
    t.shellRange = GameConfig::Enemy::Spitter::ShellRange;
    t.shellMinRange = GameConfig::Enemy::Spitter::ShellMinRange;
    t.main.radius = GameConfig::Enemy::Spitter::AreaRadius;

    t.bite.kind = GameConfig::Enemy::AttackKind::Area;        // ★ 自分の周りを噛む
    t.bite.radius = GameConfig::Enemy::Spitter::BiteRadius;
    t.bite.telegraphTime = GameConfig::Enemy::Spitter::BiteTelegraph;
    t.bite.leadTime = GameConfig::Enemy::Spitter::BiteLead;
    t.bite.anim = "Bite";                  // ★ ハチだけが持つクリップ
    t.biteRange = GameConfig::Enemy::Spitter::BiteRange;
    assert(t.biteRange >= t.shellMinRange && "遠投の死角が残っている");
    return t;
}

inline EnemyTuning MakeBossTuning()
{
    EnemyTuning t{};   // ★ attack は Area のまま（Brute と同じ）
    t.maxHp = GameConfig::Enemy::Boss::MaxHP;
    t.chaseSpeed = GameConfig::Enemy::Boss::ChaseSpeed;
    t.windupAnim = "Threat";
    t.windupLoop = false;
    t.main.leadTime = 0.3f;
    t.bodyScale = GameConfig::Enemy::Boss::BodyScale;
    t.main.radius = GameConfig::Enemy::Boss::AreaRadius;
    t.main.telegraphTime = GameConfig::Enemy::Boss::TelegraphTime;
    t.areaCooldown = GameConfig::Enemy::Boss::AreaCooldown;
    t.shakeLimitMin = GameConfig::Enemy::Boss::ShakeLimitMin;
    t.shakeLimitMax = GameConfig::Enemy::Boss::ShakeLimitMax;
    t.uninterruptible = true;
    return t;
}

class Enemy
{
public:
    enum class State
    {
        Chase,       // プレイヤーへ向かう（★ Idle は作らない。下記）
        AreaAttack,  // 範囲攻撃。予兆 → 判定 → 硬直
        Damaged,
        Dead,
    };

    Enemy(GltfActor& actor, CharacterController& controller,
          const EnemyTuning& tuning, size_t slot);

    void Update(float deltaTime, const Target& player, const Target* allies, size_t count);

    // プレイヤーや範囲攻撃の一撃。弾いて、のけぞらせる
    void TakeDamage(int amount, unsigned int attackId, float fromX, float fromZ);
    // ★ 取り付きの継続ダメージ。HP を減らすだけで、弾きも硬直もしない
    //   Damaged に入れると 0.3 秒ごとに入り直して、敵が永久に動けなくなる
    //   （取り付かれた敵が動き続けることが企画の核なので、ここは止めてはいけない）
    void TakeAttachDamage(int amount, unsigned int attackId);

    void SetAttachedCount(int n) { _attachedCount = n; }
    int AttachedCount() { return _attachedCount; }

    State CurrentState() const { return _state; }
    const char* StateName() const;
    bool IsDead() const { return _state == State::Dead; }
    int HP() const { return _hp; }
    float HPRate() const { return _tuning->maxHp ? (float)_hp / _tuning->maxHp : 0.0f; }
    Sphere BodySphere() const;

    // -- 範囲攻撃 --
    Sphere AreaSphere() const;        // 判定が出ている瞬間だけ意味を持つ
    bool IsAreaActive() const;        // ★ 1 フレームだけ true
    unsigned int AttackId() const { return _attackId; }
    // ★ 攻撃の中心。Brute は自分の足元、Spitter は狙った場所。
    //   呼ぶ側（予兆の描画とダメージ判定）は、どちらかを知る必要がない
    //   ★ AreaAttack の間だけ意味を持つ。状態で囲ってから読むこと
    const DirectX::XMFLOAT3& AttackCenter() const { return _attackCenter; }

    // ★ 「いま撃てるか」と「どこへ撃つか」を同時に決める。見つかれば _attackCenter に入る
    //   2 つの関数に分けると、種類ごとの switch が 2 か所に散る
    bool FindAttackCenter(const Target& player, const Target* allies, size_t count);
    bool FindCluster(const Target& player, const Target* allies, size_t count);
    bool FindNearest(const Target& player, const Target* allies, size_t count, float range) const;

    // -- 予兆の表示（GroundCircle に積むため）--
    bool HasTelegraph() const;        // 予兆の時間か
    float TelegraphRate() const;      // 0 → 1。ringWidth に渡す
    float AreaRadius() const;

    void Reset(const DirectX::XMFLOAT3& pos, unsigned int baseSeed);

    float Irritation() const { return _irritation; }
    float ShakeLimit() const { return _shakeLimit; }

private:
    void ChangeState(State next);

    bool ApplyDamage(int amount, unsigned int attackId);

    GltfActor& _actor;
    CharacterController& _controller;
    const EnemyTuning* _tuning;

    State _state = State::Chase;
    float _stateTime = 0.0f;
    float _prevStateTime = 0.0f;
    int _hp = _tuning->maxHp;
    const AttackProfile* _current = nullptr;
    float _cooldown = 0.0f;
    size_t _slot = 0;                  // プール内の添字。attackId の番号空間に使う
    unsigned int _hitCount = 0;
    unsigned int _attackId = 0;        // 攻撃ごとの通し番号（多段ヒット防止）
    unsigned int _lastHitAttackId = 0;
    int _attachedCount = 0;
    DirectX::XMFLOAT3 _attackCenter{};   // ★ AreaAttack の間だけ有効

    float _irritation = 0.0f;   // 取り付かれて溜まる「いらだち」
    float _shakeLimit = 0.0f;   // 溢れる量。振り払うたびに引き直す
    std::mt19937 _rng;
    unsigned int _baseSeed = 0;
    float _gap = 0.0f;
};