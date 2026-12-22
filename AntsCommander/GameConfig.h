#pragma once
#include <cstdint>
#include <algorithm>

namespace GameConfig
{
    // ------------------------------------------------------------
    // カメラ（固定）
    // ------------------------------------------------------------
    // 実際に動かして決めた値。この 3 つで「見える範囲」が決まり、
    // それがそのままステージの寸法になる（Stage::HalfWidth / HalfDepth）
    namespace Camera
    {
        constexpr float Distance = 60.0f;    // 注視点からカメラまで（m）
        constexpr float PitchDeg = 60.0f;    // 見下ろす角度。真横が 0、真上が 90
        constexpr float FovDeg = 30.0f;    // 垂直の画角
        constexpr float TargetZ = -3.0f;    // 可視範囲を原点中心に寄せるためのずらし
    }

    // ------------------------------------------------------------
    // ステージ
    // ------------------------------------------------------------
    // 画面の 4 隅を地面に落として測った値（49.5 × 38.0 m）から、
    // 端が画面の縁に触れないよう少し内側に取ってある
    namespace Stage
    {
        constexpr float HalfWidth = 24.5f;   // ±X
        constexpr float HalfDepth = 19.0f;   // ±Z
    }

    // ------------------------------------------------------------
    // 体（プレイヤー・味方・敵で共通）
    // ------------------------------------------------------------
    namespace Character
    {
        constexpr float Radius = 0.4f;       // CollisionGrid に入るには 0.5 以下
        constexpr float Gravity = -20.0f;    // m/秒²（下向きなので負）
        constexpr float JumpHeight = 1.2f;   // Phase 1 では使わないが、既定値として要る
    }

    // ------------------------------------------------------------
    // プレイヤー
    // ------------------------------------------------------------
    namespace Player
    {
        constexpr int MaxHP = 3;
        constexpr float WalkSpeed = 5.0f;   // m/秒。敵 2.5 の 2 倍、味方 4.5 より速い（釣って歩くため）
        constexpr float TurnSpeed = 12.0f;   // 向きを変える速さ
        constexpr float DamagedTime = 0.4f;   // のけぞり時間
        constexpr float InvincibleTime = 1.0f;   // 被弾後の無敵時間

        // ★ 体の半径 0.4 の 2 倍。これより長いと自分で倒せてしまい、
        // 「倒すのは味方の仕事」が崩れる。Ally::DetectRange の基準でもある
        constexpr float AttackRange = 0.8f;
        constexpr float AttackDuration = 0.5f;   // 攻撃アニメーションの長さ
        constexpr float AttackHitTime = 0.25f;   // 判定が出るまで
        constexpr float AttackCooldown = 3.0f;   // 1 ダメージ / 3 秒。弱いのは仕様どおり
        constexpr int   AttackDamage = 1;
    }

    // 味方
    namespace Ally
    {
        constexpr int   MaxHP = 2;   // ★ 範囲攻撃 2 発で死ぬ。引き剥がす窓が 1 回ある
        constexpr float AttackInterval = 1.5f;   // 敵 HP 5 を 1 体で 7.5 秒、3 体なら 2.5 秒
        constexpr float MoveSpeed = 4.5f;   // ★ プレイヤー（5.0）より遅く、敵（2.5）より速い
        constexpr float TurnSpeed = 10.0f;
        constexpr float DetectRange = 8.0f;   //  射程 
        constexpr float LeashRange = 12.0f;   //  DetectRange の 1.5 倍
        constexpr float ArriveDistance = 0.3f;   // 持ち場に着いたとみなす距離
        constexpr float SpawnSpread = 0.8f;   // ★ 体の直径。これより狭いと永久に押し合う
    }

    // 召喚
    namespace Summon
    {
        constexpr size_t Capacity = 20;   // 天井。起動時にこれだけ作る
        constexpr size_t InitialLimit = 8;   // 同時出撃数。Phase 2 の報酬で上げる
        constexpr int MaxStock = 40;
        constexpr float  Cooldown = 0.8f;   // 秒。カーソルの円が円盤 → 輪に細くなって示す
        constexpr float  MaxRange = 8.0f;   // プレイヤーからの召喚可能距離。「釣る」に意味を出す制限
    }

    // 敵
    namespace Enemy
    {
        constexpr size_t Capacity = 16;   // 天井。1 ステージは 8 体（固定配置）
        constexpr int    MaxHP = 5;   // ★ 味方 2〜3 体が数秒かかる量
        constexpr float  ChaseSpeed = 2.5f;   // ★ 味方(4.5) より遅く、プレイヤー(5.0) より遅い
        constexpr float  TurnSpeed = 6.0f;   // 味方より鈍い。回り込む余地を残す
        constexpr float  StopDistance = 0.4f;   // 相手の表面からこの距離で止まる

        // -- 範囲攻撃 --
        enum class AttackKind { Area, Shell };
        constexpr float ShakeLimitMin = 1.5f;   // ★★ いらだちゲージが溢れる量。取り付き 1 体なら
        constexpr float ShakeLimitMax = 5.0f;   // 1.5〜5.0 秒。3 体なら 1/3 の時間で溢れる
        constexpr float  AreaRange = 3.0f;   // この距離にプレイヤーが入ったら始める
        constexpr float  AreaRadius = 3.25f;   // ★ AreaRange より少し広い。踏み込んだ側は必ず動く必要がある
        // ★★ 「避ける」ではなく「なぞって指示を出す」時間。
        // 乱数で始まりが読めない分の余裕も含む。1.0 → 1.3 → 1.8 と伸びた。
        // ★ 短くすると乱数が理不尽に変わるので、ShakeLimit と独立に動かせない
        constexpr float  TelegraphTime = 1.8f;
        constexpr float  RecoverTime = 0.8f;   // 硬直。反撃の窓
        constexpr float AttackLeadTime = 0.5f;
        // ★ 硬直と合わせて攻撃間隔の「床」(3.3 秒) を作る。
        // 取り付きが何体になってもこれより速くはならず、
        // 「引き剥がして立て直す窓」が必ず開く。
        // ★ 「たくさん送った時の怖さ」を増やすなら、ShakeLimit ではなくここを下げる
        constexpr float  AreaCooldown = 2.5f;
        constexpr float  DamagedTime = 0.3f;   // のけぞり時間。取り付きダメージではここに入らない
        constexpr float  KnockbackSpeed = 3.0f;   // 弾かれる速さ。取り付きでは弾かない

        constexpr float BodyScale = 1.0f;

        namespace Spitter
        {
            // ★ Brute と違うところだけ。共通の値を 2 か所に書くと、片方だけ直す事故が起きる
            constexpr int   MaxHP = 3;      // 柔らかい。張り付けば早く落ちる
            constexpr float ChaseSpeed = 3.0f;   // 速い。味方が追いつきにくい
            constexpr float StopDistance = 7.0f;   // ★★ これが Spitter の正体
            constexpr float BodyScale = 0.75f;  // モデルができるまでの見分け
            constexpr float ShellRange = 12.0f;   // ★ stopDistance 7.0 より長い。届かないと一生撃てない
            constexpr float ShellMinRange = 3.5f;   // ★★ areaRadius より外。取り付いた味方を巻き込まない
            constexpr float AreaRadius = 2.5f;   // Brute の 3.25 より狭い。散らせば避けられる
            constexpr float BiteRange = ShellMinRange;   // ★★ 遠投の死角とぴったり同じにする
            constexpr float BiteRadius = 1.6f;            // 噛みつきの届く範囲
            constexpr float BiteTelegraph = 0.6f;            // 近いぶん短い。避ける距離も短いので釣り合う
            constexpr float BiteLead = 0.25f;           // Bite クリップを見て決める
        }

        namespace Boss
        {
            // ★ Brute と違うところだけ。攻撃の種類は変えない（新しいコードを書かずに山場を作る）
            constexpr int   MaxHP = 30;     // ★ 調整の主つまみ。味方 8 体で 10〜20 秒
            constexpr float ChaseSpeed = 1.8f;   // 遅い。逃げれば必ず振り切れる
            constexpr float BodyScale = 1.8f;   // 大きさだけで「別格」が伝わる
            constexpr float AreaRadius = 4.5f;   // Brute 3.25 より広い。群れを「遠くへ」動かす必要がある
            constexpr float TelegraphTime = 2.2f;   // 広いぶん長く見せる。理不尽にしない
            constexpr float AreaCooldown = 2.0f;   // 2.5 → 2.0。単体なので手を休ませない
            constexpr float ShakeLimitMin = 1.0f;   // ★ 取り付きを早く振り払う。群がるだけでは倒せない
            constexpr float ShakeLimitMax = 3.0f;
        }
    }

    namespace Selection
    {
        constexpr float Radii[] = { 1.2f, 2.5f, 5.0f };
        constexpr int RadiiCount = (int)std::size(Radii);
        constexpr int   DefaultStep = 1;
        constexpr float Spacing = 0.8f;   // 指示先で散らす間隔 = 体の直径
    }

    // ラン（周回）
    namespace Run
    {
        constexpr size_t StageCount = 3;   // ★ まず 3 ステージで一周できる形にする（01-企画.md）
        struct StageComposition { size_t brute; size_t spitter; size_t boss; };
        constexpr StageComposition Stages[StageCount] = {
            { 3, 0, 0 },
            { 4, 2, 0 },
            { 2, 2, 1 },   // ステージ 3
        };
        constexpr size_t TotalEnemies(const StageComposition& c) { return c.brute + c.spitter + c.boss; }
        constexpr size_t MaxBrute() { size_t m = 0; for (auto& s : Stages) if (s.brute > m) m = s.brute;   return m; }
        constexpr size_t MaxSpitter() { size_t m = 0; for (auto& s : Stages) if (s.spitter > m) m = s.spitter; return m; }
        constexpr size_t MaxBoss() { size_t m = 0; for (auto& s : Stages) if (s.boss > m) m = s.boss; return m; }
        // ★ 配置が足りないとステージ 3 で敵が湧かず、即 RunCleared になる。
        //   手順 7 の「起動直後に即 CLEAR」と同じ形の事故なので、ここで止める
        static_assert(TotalEnemies(Stages[StageCount - 1]) <= Enemy::Capacity,
            "編成の合計が Enemy::Capacity を超えている");
    }
}