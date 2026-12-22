#pragma once
#include <DirectXMath.h>
#include "Collision.h"
#include "GameConfig.h"
#include "UnitMotion.h"

class GltfActor;
class CharacterController;
class Input;

struct PlayerTuning
{
    int maxHp = GameConfig::Player::MaxHP;
    float attackRange = GameConfig::Player::AttackRange;
    float attackCooldown = GameConfig::Player::AttackCooldown;
    float walkSpeed = GameConfig::Player::WalkSpeed;
};

// 操作キャラクター 1 体の「判断」を受け持つ
// 見た目は GltfActor、体は CharacterController が持ち、このクラスは
// 「入力を受けて、今どの状態で、次に何をするか」だけを決める
class Player
{
public:
    // プレイヤーの状態。同時に 1 つしか成立しない
    enum class State
    {
        Move,      // 移動・ジャンプができる通常状態
        Damaged,   // 被弾してのけぞっている
        Dead,      // 死亡。操作を受け付けない
    };

    Player(GltfActor& actor, CharacterController& controller);

    // -- 毎フレームの更新 --
    // @param cameraYaw 移動方向の基準となるカメラの向き
    // @param inputEnabled ImGui が入力を使っているときは false
    void Update(float deltaTime, const Input& input, bool inputEnabled,
        const Target* targets, size_t count);

    // -- 外からの働きかけ --
    void TakeDamage(int amount);

    // -- 状態の取得 --
    State CurrentState() const { return _state; }
    const char* StateName() const;
    int HP() const { return _hp; }
    float HPRate() const {
        return (_tuning.maxHp != 0)
            ? static_cast<float>(_hp) / _tuning.maxHp : 0.0f;
    }

    PlayerTuning& Tuning() { return _tuning; }

    // -- 当たり判定 --
    Sphere BodySphere() const;     // 自分の体
    Sphere AttackSphere() const;

    bool IsAttackActive() const;
    unsigned int AttackId() const { return _attackId; }

    void Reset(const DirectX::XMFLOAT3& pos);

    // -- 調整値（ImGui から変更する） --
    void SetWalkSpeed(float s) { _tuning.walkSpeed = s; }
    float WalkSpeed() const { return _tuning.walkSpeed; }

private:
    // -- 内部処理 --
    // 状態を切り替える（アニメーションの変更もここでまとめて行う）
    void ChangeState(State next);
    void UpdateMove(float deltaTime, const Input& input, bool inputEnabled);

    // 指定した方向へ体を向ける（急に回らないよう補間する）
    // @param dirX 向きたい方向（正規化済み）
    // @param dirZ 同上
    void FaceTowards(float dirX, float dirZ, float deltaTime);

    // 攻撃の判定が届く範囲に、生きている相手がいるか
    bool FindEnemyInRange(const Target* targets, size_t count) const;

    // -- 定数 --
    float TurnSpeed = GameConfig::Player::TurnSpeed;       // 向きを変える速さ
    float DamagedTime = GameConfig::Player::DamagedTime;      // のけぞっている時間
    float InvincibleTime = GameConfig::Player::InvincibleTime;   // 被弾後の無敵時間
    static constexpr float IdleDelay = 0.08f;   // これだけ入力が無ければ Idle へ

    // -- 参照するもの（所有しない） --
    GltfActor& _actor;
    CharacterController& _controller;

    // -- 状態 --
    State _state = State::Move;
    float _stateTime = 0.0f;        // 今の状態になってからの経過秒数
    PlayerTuning _tuning;
    int _hp = _tuning.maxHp;
    float _invincibleTime = 0.0f;   // 残りの無敵時間
    float _noInputTime = 0.0f;

    // -- 攻撃（State には入れない。移動と同時に成立する） --
    // ★ 攻撃中も歩ける。このゲームのプレイヤーの仕事は釣って歩くことなので、
    //   自動攻撃のたびに足が止まると操作が成立しない
    float _attackTime = -1.0f;      // 攻撃開始からの経過秒。負なら攻撃していない
    float _attackCooldown = 0.0f;   // 次に出せるまでの残り秒
    unsigned int _attackId = 0;
    unsigned int _hitCount = 0;
    static constexpr unsigned int PlayerSlot = 100;
};
