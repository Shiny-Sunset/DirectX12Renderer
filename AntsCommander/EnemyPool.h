#pragma once
#include <DirectXMath.h>
#include <memory>
#include <vector>
#include <array>
#include "GameConfig.h"
#include "UnitMotion.h"
#include "Enemy.h"   // EnemyTuning を値で持つので実体が要る

class Dx12Wrapper;
class GltfRenderer;
class GltfModel;
class GltfActor;
class CharacterController;

class EnemyPool
{
public:
    EnemyPool(Dx12Wrapper& dx12, GltfRenderer& renderer, const std::array<GltfModel*, EnemyKindCount>& models);
    ~EnemyPool();

    bool Init();                  // 天井ぶん（20）を起動時に作る

    bool Spawn(const DirectX::XMFLOAT3& pos, EnemyKind kind);    // 上限に達していれば false
    void Update(float deltaTime, const Target& player, const Target* allies, size_t count);
    void UpdateActors(float deltaTime);          // ★ 当たり判定の解決後
    void Draw();
    void DrawShadow();
    void ResetAll();
    void ResetTunings();

    size_t ActiveCount() const;
    size_t ActiveLimit() const { return _activeLimit; }
    void SetActiveLimit(size_t n);
    size_t Capacity() const { return _enemies.size(); }
    void SetBaseSeed(unsigned int seed) { _baseSeed = seed; }

    size_t Size() const { return _enemies.size(); }
    Enemy* At(size_t i) { return _enemies[i].get(); }
    bool IsActive(size_t i) const { return _active[i]; }
    EnemyKind SlotKind(size_t i) const { return _slotKind[i]; }

    // ★ Init の直後に 1 回だけ呼び、Application の _allControllers に足してもらう
    void AppendControllers(std::vector<CharacterController*>& out);

    EnemyTuning& Tuning(EnemyKind k) { return _tunings[static_cast<size_t>(k)]; }

private:
    Dx12Wrapper& _dx12;
    GltfRenderer& _renderer;
    std::array<GltfModel*, EnemyKindCount> _models;
    std::vector<EnemyKind> _slotKind;   // ★ スロットの種類。起動時に決めて変えない

    std::array<EnemyTuning, EnemyKindCount> _tunings;

    std::vector<std::unique_ptr<GltfActor>> _actors;
    std::vector<std::unique_ptr<CharacterController>> _controllers;
    std::vector<std::unique_ptr<Enemy>> _enemies;
    std::vector<bool> _active;
    size_t _activeLimit = 0;
    unsigned int _baseSeed = 0;
};