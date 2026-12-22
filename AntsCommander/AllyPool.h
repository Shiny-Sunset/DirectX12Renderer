#pragma once
#include <DirectXMath.h>
#include <memory>
#include <vector>
#include "GameConfig.h"
#include "UnitMotion.h"
#include "Ally.h"   // AllyTuning を値で持つので実体が要る

class Dx12Wrapper;
class GltfRenderer;
class GltfModel;
class GltfActor;
class CharacterController;

class AllyPool
{
public:
    AllyPool(Dx12Wrapper& dx12, GltfRenderer& renderer, GltfModel& model);
    ~AllyPool();

    bool Init(size_t capacity);                  // 天井ぶん（20）を起動時に作る

    bool Spawn(const DirectX::XMFLOAT3& pos);    // 上限に達していれば false
    void Update(float deltaTime, const Target* targets, size_t count);
    void UpdateActors(float deltaTime);          // ★ 当たり判定の解決後
    void Draw();
    void DrawShadow();
    void ResetAll();

    size_t ActiveCount() const;
    size_t ActiveLimit() const { return _activeLimit; }
    void SetActiveLimit(size_t n);
    size_t Capacity() const { return _allies.size(); }
    // ★ 生きている味方の数。ActiveCount は死亡アニメ再生中のものも含むので、
    //   「何匹生き残ったか」にはこちらを使う
    size_t AliveCount() const;

    size_t Size() const { return _allies.size(); }
    Ally* At(size_t i) const { return _allies[i].get(); }
    bool IsActive(size_t i) const { return _active[i]; }

    // ★ Init の直後に 1 回だけ呼び、Application の _allControllers に足してもらう
    void AppendControllers(std::vector<CharacterController*>& out);

    AllyTuning& Tuning() { return _tuning; }
    const AllyTuning& Tuning() const { return _tuning; }

private:
    Dx12Wrapper& _dx12;
    GltfRenderer& _renderer;
    GltfModel& _model;

    AllyTuning _tuning;

    std::vector<std::unique_ptr<GltfActor>> _actors;
    std::vector<std::unique_ptr<CharacterController>> _controllers;
    std::vector<std::unique_ptr<Ally>> _allies;
    std::vector<bool> _active;
    size_t _activeLimit = 0;
};