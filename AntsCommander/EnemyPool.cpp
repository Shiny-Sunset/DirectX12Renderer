#include <algorithm>
#include "EnemyPool.h"
#include "Dx12Wrapper.h"
#include "GltfRenderer.h"
#include "GltfModel.h"
#include "GltfActor.h"
#include "CharacterController.h"
#include "Enemy.h"
#include "Util.h"

EnemyPool::EnemyPool(Dx12Wrapper& dx12, GltfRenderer& renderer, const std::array<GltfModel*, EnemyKindCount>& models)
    :_dx12(dx12), _renderer(renderer), _models(models)
{
}

EnemyPool::~EnemyPool()
{

}

bool EnemyPool::Init()
{
    ResetTunings();
    // ★ 種類ごとに必要な数だけ作る。モデルが違うので、スロットは種類ごとに分かれる
    const size_t counts[EnemyKindCount] = {
        GameConfig::Run::MaxBrute(), GameConfig::Run::MaxSpitter(), GameConfig::Run::MaxBoss(),
    };

    for (size_t k = 0; k < EnemyKindCount; ++k)
    {
        const EnemyTuning& t = _tunings[k];
        for (size_t n = 0; n < counts[k]; ++n)
        {
            auto actor = std::make_unique<GltfActor>(_dx12, _renderer, *_models[k]);
            if (!actor->Init()) return false;
            actor->SetVisible(false);
            actor->SetScale(t.bodyScale);          // ★ 種類が固定なので Init で入れてよい
            _actors.push_back(std::move(actor));

            auto ctrl = std::make_unique<CharacterController>(*_actors.back());
            ctrl->SetRadius(GameConfig::Character::Radius * t.bodyScale);
            ctrl->SetCollisionEnabled(false);
            _controllers.push_back(std::move(ctrl));

            const size_t i = _enemies.size();
            _enemies.push_back(std::make_unique<Enemy>(*_actors[i], *_controllers[i], t, i));
            _slotKind.push_back(static_cast<EnemyKind>(k));
            _active.push_back(false);
        }
    }
    _activeLimit = _enemies.size();
    return true;
}

void EnemyPool::AppendControllers(std::vector<CharacterController*>& out)
{
    for (size_t i = 0; i < _controllers.size(); ++i)
    {
        out.push_back(_controllers[i].get());
    }
}

bool EnemyPool::Spawn(const DirectX::XMFLOAT3& pos, EnemyKind kind)
{
    for (size_t i = 0; i < _activeLimit; ++i)
    {
        if (_slotKind[i] != kind) continue;   // ★ このスロットは別のモデル
        if (_active[i]) continue;

        _active[i] = true;
        _enemies[i]->Reset(pos, _baseSeed);
        _actors[i]->SetVisible(true);
        _controllers[i]->SetCollisionEnabled(true);
        _actors[i]->Update(0.0f);
        return true;
    }
    return false;
}

void EnemyPool::Update(float deltaTime, const Target& player, const Target* allies, size_t count)
{
    for (size_t i = 0; i < _enemies.size(); ++i)
    {
        if (!_active[i]) continue;

        _enemies[i]->Update(deltaTime, player, allies, count);

        if (!_actors[i]->IsVisible())
        {
            _active[i] = false;
            _controllers[i]->SetCollisionEnabled(false);
        }
    }
}

void EnemyPool::UpdateActors(float deltaTime)
{
    for (size_t i = 0; i < _actors.size(); ++i)
    {
        if (!_active[i]) continue;
        _actors[i]->Update(deltaTime);
    }
}

void EnemyPool::Draw()
{
    for (size_t k = 0; k < EnemyKindCount; ++k)
    {
        _renderer.SetModelHeap(*_models[k]);
        for (size_t i = 0; i < _actors.size(); ++i)
            if (_active[i] && _slotKind[i] == static_cast<EnemyKind>(k))
                _actors[i]->Draw();
    }
}

void EnemyPool::DrawShadow()
{
    for (size_t i = 0; i < _actors.size(); ++i)
        if (_active[i]) _actors[i]->DrawShadow();
}

void EnemyPool::ResetAll()
{
    for (size_t i = 0; i < _active.size(); ++i)
    {
        _active[i] = false;
        _actors[i]->SetVisible(false);
        _controllers[i]->SetCollisionEnabled(false);
    }
}

void EnemyPool::ResetTunings()
{
    _tunings[static_cast<size_t>(EnemyKind::Brute)] = EnemyTuning{};
    _tunings[static_cast<size_t>(EnemyKind::Spitter)] = MakeSpitterTuning();
    _tunings[static_cast<size_t>(EnemyKind::Boss)] = MakeBossTuning();
    for (const auto& t : _tunings)
        assert((t.main.kind == GameConfig::Enemy::AttackKind::Shell) == (t.shellRange > 0.0f));
}

size_t EnemyPool::ActiveCount() const
{
    size_t cnt = 0;
    for (size_t i = 0; i < _active.size(); ++i)
    {
        if (_active[i]) ++cnt;
    }
    return cnt;
}

void EnemyPool::SetActiveLimit(size_t n)
{
    _activeLimit = std::min(n, _enemies.size());

    // 上限を下げたとき、範囲外で生きているものを片付ける
    // （放っておくと、倒されるまで残り続けて数が合わなくなる）
    for (size_t i = _activeLimit; i < _active.size(); ++i)
    {
        if (!_active[i]) continue;
        _active[i] = false;
        _actors[i]->SetVisible(false);
        _controllers[i]->SetCollisionEnabled(false);
    }
}