#pragma once
#include <Windows.h>
#include <DirectXMath.h>
#include <memory>
#include <vector>
#include <optional>
#include "GameConfig.h"
#include "Collision.h"
#include "GameTimer.h"
#include "Input.h"
#include "UnitMotion.h"
#include "Reward.h"

class Dx12Wrapper;
class FontAtlas;
class SpriteRenderer;
class DebugUI;
class GltfRenderer;
class GltfModel;
class GltfActor;
class CharacterController;
class Player;
class AllyPool;
class EnemyPool;
class Summoner;
class Selection;
class Ground;
class GroundCircle;
class Pera;

// アプリケーション全体を受け持つシングルトンクラス
// ウィンドウの生成、メッセージループ、各オブジェクトの所有を行う
class Application
{
public:
    enum class GameState { Title, Playing, StageCleared, RunCleared, Reward, GameOver };
    static Application& Instance();

    bool Init();
    void Run();

    void Terminate();

    SIZE GetWindowSize() const;

    enum class DisplayMode { Windowed1080, Windowed720, Fullscreen };
    void RequestDisplayMode(DisplayMode m) { _pendingMode = m; }

    Input& InputRef() { return _input; }
    // ウィンドウプロシージャから呼ばれる
    void OnResize(int w, int h);

private:
    Application() = default;
    ~Application() = default;
    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    bool CreateGameWindow();
    void ApplyDisplayMode(DisplayMode mode);
    void SetClientSize(int w, int h);
    void BeginStage(size_t index);
    void BeginRun();

    void BuildDebugUI();

    // 画面の 4 隅を地面に落として、見えている範囲をデバッグ UI に出す
    // ステージの寸法を決めるための計測。決まったら消してよい
    void ShowVisibleGroundArea();

    void ResolveAttacks();
    void ResolveCollisions();

    void ClampToStage(CharacterController& c) const;

    size_t RemainingEnemies() const;
    void SpawnStageEnemies(const GameConfig::Run::StageComposition& comp);
    void ApplyReward(size_t index);
    // -- ウィンドウ --
    WNDCLASSEX _windowClass = {};
    HWND _hwnd = nullptr;
    LONG_PTR _savedStyle = 0;      // フルスクリーンに入る前のスタイル
    RECT _savedRect = {};          // 同じく位置とサイズ
    DisplayMode _displayMode = DisplayMode::Windowed1080;
    std::optional<DisplayMode> _pendingMode;   // 描画の途中で切り替えられないので持ち越す

    // -- 描画 --
    std::unique_ptr<Dx12Wrapper> _dx12;
    std::unique_ptr<GltfRenderer> _gltfRenderer;
    std::unique_ptr<Ground> _ground;
    std::unique_ptr<GroundCircle> _groundCircle;
    std::unique_ptr<Pera> _pera;

    // -- UI --
    std::unique_ptr<FontAtlas> _fontSmall;
    std::unique_ptr<FontAtlas> _fontLarge;
    std::vector<FontAtlas*> _fonts;
    std::unique_ptr<SpriteRenderer> _ui;
    std::unique_ptr<DebugUI> _debugUI;

    // -- モデル（マイルストーン 0 では 1 体だけ）--
    std::unique_ptr<GltfModel> _modelGirl;   // プレイヤー
    std::unique_ptr<GltfModel> _modelAnt;    // 味方
    std::unique_ptr<GltfModel> _modelPillbug;
    std::unique_ptr<GltfModel> _modelHornet;
    std::unique_ptr<GltfModel> _modelMantis;
    std::unique_ptr<GltfActor> _playerActor;
    std::unique_ptr<CharacterController> _playerController;

    // -- ゲームシステム --
    std::unique_ptr<Player> _playerLogic;
    std::unique_ptr<AllyPool> _allyPool;
    std::unique_ptr<Summoner> _summoner;
    std::unique_ptr<Selection> _selection;
    std::unique_ptr<EnemyPool> _enemyPool;
    std::vector<CharacterController*> _allControllers;

    UINT _titleImageSlot = 0;
    CollisionGrid _collisionGrid;
    std::vector<int> _candidates;
    GameState _gameState = GameState::Title;
    float _resultTime = 0.0f;
    std::mt19937 _rewardRng;
    std::array<size_t, RewardCategoryCount> _offer{};

    GameTimer _timer;
    Input _input;

    size_t _stageIndex = 0;

    // -- 解像度に追従する UI の倍率 --
    float _uiScale = 1.0f;
    int _fontSmallPx = 0;
    int _fontLargePx = 0;

    // -- 固定カメラ --
    // ステージが画面に収まる位置。ImGui で動かして決めてから定数にする
    // z を手前にずらしてあるのは、見下ろすカメラの可視範囲が注視点より奥へ
    // 広がるため。-3 にすると見える範囲が原点を中心に対称になる
    // （当たり判定のグリッドもシャドウマップの箱も原点中心なので、そろえる）
    DirectX::XMFLOAT3 _cameraTarget{ 0.0f, 0.0f, GameConfig::Camera::TargetZ };

    // 固定カメラなので、視点そのものではなく「注視点からの距離」と
    // 「見下ろす角度」で持つ。こうしないと距離だけを動かせない
    //
    // ★ 距離と画角は、見える広さに対しては同じ働きをする
    //      見える広さ ≒ 2 × 距離 × tan(画角 / 2)
    //    どちらを動かしても「キャラクターを大きく、かつ広く映す」はできない。
    //    積が決まると、キャラクターの大きさとステージの広さは引き換えになる
    //
    // ★ 2 つで違うのは遠近の強さだけ
    //    遠くから狭い画角で見るほど平行投影に近づき、
    //    手前と奥でキャラクターの大きさが変わらなくなる（指揮しやすい）
    // 実際に動かして決めた値。見える範囲は 49.5 x 38.0 m、1m が約 34px（1080p）
    float _cameraDistance = GameConfig::Camera::Distance;    // 注視点からカメラまで（m）
    float _cameraPitchDeg = GameConfig::Camera::PitchDeg;    // 見下ろす角度。真横が 0、真上が 90
    float _cameraFovDeg = GameConfig::Camera::FovDeg;      // 垂直の画角

    // 上の 3 つから毎フレーム計算する。描画にはこちらを渡す
    DirectX::XMFLOAT3 _cameraEye{ 0.0f, 28.0f, -20.0f };

    bool _cursorOnGround = false;
    DirectX::XMFLOAT3 _cursorGround = {};

    bool _showDebugUI = true;

    bool _showRanges = false;

    std::vector<Target> _enemyTargets;
    std::vector<Target> _allyTargets;
    std::vector<int> _attached;
    unsigned int _baseSeed = 0;

    int _debugSpawnKind = 0;
};