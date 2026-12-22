#include "Player.h"
#include "GltfActor.h"
#include "CharacterController.h"
#include "Input.h"
#include "UnitMotion.h"
#include <algorithm>
#include <cmath>

Player::Player(GltfActor& actor, CharacterController& controller)
	: _actor(actor), _controller(controller)
{
}

void Player::Update(float deltaTime, const Input& input, bool inputEnabled, const Target* targets, size_t count)
{
	_stateTime += deltaTime;
	_invincibleTime = std::max(0.0f, _invincibleTime - deltaTime);

	switch (_state)
	{
	case State::Move:
	{
		if (_attackTime >= 0.0f)
		{
			_attackTime += deltaTime;
			if (_attackTime >= GameConfig::Player::AttackDuration) _attackTime = -1.0f;
		}
		else if (_state == State::Move)
		{
			_attackCooldown -= deltaTime;
			if (_attackCooldown <= 0.0f && FindEnemyInRange(targets, count))
			{
				_attackTime = 0.0f;
				_attackCooldown = GameConfig::Player::AttackCooldown;
				// ★ 敵は味方とプレイヤーの両方からダメージを受ける。番号空間を分ける
				++_hitCount;
				_attackId = PlayerSlot * 1000000u + _hitCount;
				_actor.PlayAnimation("Attack", 0.05f, false);
			}
		}
		UpdateMove(deltaTime, input, inputEnabled);
		break;
	}

	case State::Damaged:
	{
		_controller.SetMoveVelocity(0.0f, 0.0f);
		if (_stateTime >= DamagedTime)
		{
			ChangeState(State::Move);
		}
		break;
	}

	case State::Dead:
	{
		_controller.SetMoveVelocity(0.0f, 0.0f);
		break;
	}
	default: break;
	}
}

void Player::TakeDamage(int amount)
{
	if (_state == State::Dead) return;
	if (_invincibleTime > 0.0f) return;   // 無敵中は無視

	_hp -= amount;
	_invincibleTime = InvincibleTime;
	ChangeState(_hp > 0 ? State::Damaged : State::Dead);
}

const char* Player::StateName() const
{
	switch (_state)
	{
	case State::Move:    return "Move";
	case State::Damaged: return "Damaged";
	case State::Dead:    return "Dead";
	}
	return "Unknown";
}

Sphere Player::BodySphere() const
{
	return _controller.BodySphere();
}

void Player::Reset(const DirectX::XMFLOAT3& pos)
{
	_hp = _tuning.maxHp;
	_state = State::Move;      // ChangeState だと同じ状態のとき何もしないので直接代入する
	_stateTime = 0.0f;
	_invincibleTime = 0.0f;
	_attackTime = -1.0f;
	_attackCooldown = 0.0f;
	_noInputTime = 0.0f;

	_actor.SetPosition(pos);
	_actor.SetRotationY(0.0f);
	_actor.SetVisible(true);
	_actor.PlayAnimation("Idle", 0.0f);

	_controller.Reset();
}

void Player::ChangeState(State next)
{
	if (_state == next) return;

	_state = next;
	_stateTime = 0.0f;

	// 状態に応じたアニメーションは、ここだけで切り替える
	switch (_state)
	{
	case State::Move:    /* Move 中は UpdateMove がアニメーションを決める */ break;
	case State::Damaged: _actor.PlayAnimation("Damaged", 0.05f, false); break;
	case State::Dead:    _actor.PlayAnimation("Dead", 0.2f, false); break;
	default:
		break;
	}
}

void Player::UpdateMove(float deltaTime, const Input& input, bool inputEnabled)
{
	// -- 1. 入力を「前後」「左右」の量に変換する --
	float inputX = 0.0f;   // 右が +
	float inputZ = 0.0f;   // 前が +
	if (inputEnabled)
	{
		if (input.IsPressed('W')) inputZ += 1.0f;
		if (input.IsPressed('S')) inputZ -= 1.0f;
		if (input.IsPressed('D')) inputX += 1.0f;
		if (input.IsPressed('A')) inputX -= 1.0f;
	}

	const bool onGround = _controller.IsGrounded();

	// -- 2. ジャンプ --
	if (inputEnabled && input.IsTriggered(VK_SPACE))
	{
		_controller.Jump();
	}

	// -- 3. 移動 --
	if (inputX == 0.0f && inputZ == 0.0f)
	{
		// 打ち消し合い（A+D や W+S の同時押し）は正しく 0 になる
		// ハードウェア側も同じ式で畳んでから比べる
		const int asyncX = ((GetAsyncKeyState('D') & 0x8000) ? 1 : 0)
			- ((GetAsyncKeyState('A') & 0x8000) ? 1 : 0);
		const int asyncZ = ((GetAsyncKeyState('W') & 0x8000) ? 1 : 0)
			- ((GetAsyncKeyState('S') & 0x8000) ? 1 : 0);

		//if ((asyncX != 0 || asyncZ != 0) && input.IsWindowActive())
		//{
		//	++_inputDropCount;
		//	_lastDropWasUi = !inputEnabled;
		//}

		_noInputTime += deltaTime;
		_controller.SetMoveVelocity(0.0f, 0.0f);   // 速度を止めるのを忘れずに
		// 1 フレームだけ入力が落ちても Idle へ行かない
		// 入力はフレーム単位で欠けることがあるので、しきい値は時間で持つ
		if (_attackTime < 0.0f)
		{
			if (onGround && _noInputTime >= IdleDelay) _actor.PlayAnimation("Idle");
		}
	}
	else
	{
		_noInputTime = 0.0f;
		// カメラの向きを基準に、ワールドでの進行方向を作る
		const DirectX::XMFLOAT3 forward = { 0.0f, 0.0f, 1.0f };
		// cross(up, forward) の展開。up = (0,1,0) で forward.y = 0 なので、
		// 外積の 9 項のうち 7 項が消えて (fz, 0, -fx) になる
		const DirectX::XMFLOAT3 right = { 1.0f, 0.0f, 0.0f };

		DirectX::XMVECTOR dir = DirectX::XMVectorAdd(
			DirectX::XMVectorScale(DirectX::XMLoadFloat3(&forward), inputZ),
			DirectX::XMVectorScale(DirectX::XMLoadFloat3(&right), inputX));
		dir = DirectX::XMVector3Normalize(dir);

		DirectX::XMFLOAT3 d;
		DirectX::XMStoreFloat3(&d, dir);

		_controller.SetMoveVelocity(d.x * _tuning.walkSpeed, d.z * _tuning.walkSpeed);
		FaceTowards(d.x, d.z, deltaTime);

		if (_attackTime < 0.0f)
		{
			if (onGround) _actor.PlayAnimation("Walk");
		}
	}

	// -- 4. 空中のアニメーション --
	if (_attackTime < 0.0f)
	{
		if (!onGround) _actor.PlayAnimation("Fall", 0.1f);
	}
}

void Player::FaceTowards(float dirX, float dirZ, float deltaTime)
{
	const float targetYaw = atan2f(dirX, dirZ);
	const float diff = DirectX::XMScalarModAngle(targetYaw - _actor.RotationY());
	_actor.SetRotationY(_actor.RotationY() + diff * std::min(1.0f, TurnSpeed * deltaTime));
}

Sphere Player::AttackSphere() const
{
	const float yaw = _actor.RotationY();
	const auto& p = _actor.Position();
	const float d = _tuning.attackRange;
	return { { p.x + sinf(yaw) * d, p.y + 0.4f, p.z + cosf(yaw) * d }, d };
}

// ★ 判定が出る位置（体の正面）で測る。体の中心で測ると背後の敵に空振りする
//   AttackSphere をそのまま使うので、「振る条件」と「当たる条件」がずれない
bool Player::FindEnemyInRange(const Target* targets, size_t count) const
{
	const Sphere atk = AttackSphere();
	for (size_t i = 0; i < count; ++i)
	{
		if (!targets[i].alive) continue;
		const float dx = targets[i].position.x - atk.center.x;
		const float dz = targets[i].position.z - atk.center.z;
		const float reach = atk.radius + targets[i].radius;
		if (dx * dx + dz * dz <= reach * reach) return true;
	}
	return false;
}

bool Player::IsAttackActive() const
{
	return _attackTime >= GameConfig::Player::AttackHitTime
		&& _attackTime < GameConfig::Player::AttackHitTime + 0.1f;
}