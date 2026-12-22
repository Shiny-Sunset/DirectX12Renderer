#include <algorithm>
#include "AllyPool.h"
#include "Dx12Wrapper.h"
#include "GltfRenderer.h"
#include "GltfModel.h"
#include "GltfActor.h"
#include "CharacterController.h"
#include "Ally.h"
#include "Util.h"

AllyPool::AllyPool(Dx12Wrapper& dx12, GltfRenderer& renderer, GltfModel& model)
    :_dx12(dx12), _renderer(renderer), _model(model)
{
}

AllyPool::~AllyPool()
{

}

bool AllyPool::Init(size_t capacity)
{
    for (size_t i = 0; i < capacity; ++i)
    {
        auto actor = std::make_unique<GltfActor>(_dx12, _renderer, _model);
        if (!actor->Init()) return false;
        actor->SetVisible(false);          // 最初は非表示
        _actors.push_back(std::move(actor));

        auto ctrl = std::make_unique<CharacterController>(*_actors.back());
        ctrl->SetRadius(GameConfig::Character::Radius);
        ctrl->SetCollisionEnabled(false);  // 使用中になるまで判定しない
        _controllers.push_back(std::move(ctrl));

        _allies.push_back(std::make_unique<Ally>(*_actors[i], *_controllers[i], _tuning, i));
        _active.push_back(false);
    }
    _activeLimit = capacity;
    return true;
}

void AllyPool::AppendControllers(std::vector<CharacterController*>& out)
{
    for (size_t i = 0; i < _controllers.size(); ++i)
    {
        out.push_back(_controllers[i].get());
    }
}

bool AllyPool::Spawn(const DirectX::XMFLOAT3& pos)
{
    for (size_t i = 0; i < _activeLimit; ++i)
    {
        if (_active[i]) continue;   // 使用中は飛ばす

        _active[i] = true;
        // 同じ点に重ねると ResolveXZ が全員を同じ向きへ逃がして 1 列に潰れる
        // 黄金角でずらすと、何体出しても均等にばらける
        const float ang = static_cast<float>(i) * 2.39996f;
        const float r = GameConfig::Ally::SpawnSpread * sqrtf(static_cast<float>(i) + 0.5f);
        DirectX::XMFLOAT3 spread = pos;
        spread.x += cosf(ang) * r;
        spread.z += sinf(ang) * r;
        _allies[i]->Reset(spread);
        _actors[i]->SetVisible(true);
        _controllers[i]->SetCollisionEnabled(true);
        _actors[i]->Update(0.0f);
        return true;
    }
    return false;   // 空きが無い（同時出現数の上限に達している）
}

void AllyPool::Update(float deltaTime, const Target* targets, size_t count)
{
    for (size_t i = 0; i < _allies.size(); ++i)
    {
        if (!_active[i]) continue;

        _allies[i]->Update(deltaTime, targets, count);

        if (!_actors[i]->IsVisible())
        {
            _active[i] = false;
            _controllers[i]->SetCollisionEnabled(false);
        }
    }
}

void AllyPool::UpdateActors(float deltaTime)
{
    for (size_t i = 0; i < _actors.size(); ++i)
    {
        if (!_active[i]) continue;
        _actors[i]->Update(deltaTime);
    }
}

void AllyPool::Draw()
{
    _renderer.SetModelHeap(_model);   // ← ここ 1 回
    for (size_t i = 0; i < _actors.size(); ++i)
        if (_active[i]) _actors[i]->Draw();
}

void AllyPool::DrawShadow()
{
    for (size_t i = 0; i < _actors.size(); ++i)
        if (_active[i]) _actors[i]->DrawShadow();
}

void AllyPool::ResetAll()
{
    for (size_t i = 0; i < _active.size(); ++i)
    {
        _active[i] = false;
        _actors[i]->SetVisible(false);
        _controllers[i]->SetCollisionEnabled(false);
    }
}

size_t AllyPool::ActiveCount() const
{
    size_t cnt = 0;
    for (size_t i = 0; i < _active.size(); ++i)
    {
        if (_active[i]) ++cnt;
    }
    return cnt;
}

void AllyPool::SetActiveLimit(size_t n)
{
    _activeLimit = std::min(n, _allies.size());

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

size_t AllyPool::AliveCount() const
{
    size_t n = 0;
    for (size_t i = 0; i < _active.size(); ++i)
        if (_active[i] && !_allies[i]->IsDead()) ++n;
    return n;
}