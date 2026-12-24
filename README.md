# DirectX12Renderer

DirectX 12 でレンダラーを自作し、その上で 3D アクションゲームを 2 本制作したリポジトリです。ウィンドウ生成から順に積み上げ、モデルの読み込み・スキニング・影・マルチパスレンダリングまでを実装したあと、レンダラーを静的ライブラリとして切り出し、Blender で自作したモデルを使ったゲームを載せています。

ゲームエンジンは使用していません。描画・当たり判定・ゲームの仕組みは、DirectXTex / cgltf / Dear ImGui 以外すべて自作です。

| | ゲーム | 内容 |
|---|---|---|
| 1 本目 | **DANGO DEFENSE** | 中央の「ダンゴムシの王」を、湧いてくるアリの群れから守る防衛アクション |
| 2 本目 | **ANTS COMMANDER** | アリを召喚して指揮し、虫の敵を倒していくアクション（全 3 ステージ） |

2 本目は、1 本目から切り出したレンダラーだけを使って制作しています。**このために新しく書いた描画機能は地面に円を描く `Renderer/Prim/GroundCircle` 1 つだけ**で、残りはすべて既存のまま使えました。ゲーム固有のシェーダーも 0 本で、`Renderer/Shaders/` だけで動いています。

## ゲームの概要

### DANGO DEFENSE（1 本目）

中央にいる「ダンゴムシの王」を、四隅の巣穴から湧いてくるアリの群れから守るゲームです。倒したアリの数と、守り切った時間がスコアになります。

### ANTS COMMANDER（2 本目）

アリを召喚して指揮するゲームです。プレイヤー自身の攻撃は 3 秒に 1 ダメージしかなく、**敵を倒すのは味方のアリの仕事**です。

敵は攻撃の前に、足元へ赤い円を広げます。円が閉じきるまでの 1.8 秒のあいだに、マウスで群れをなぞって選択し、円の外へ逃がします。倒されたアリは戻ってこない**在庫制**なので、送り込むだけでは最後のステージまで数が足りません。

全 3 ステージで、クリアするたびに 3 つの報酬から 1 つを選び、味方・自分・在庫のいずれかを強化します。敵はダンゴムシ（範囲攻撃）、ハチ（遠投と噛みつき）、カマキリ（ボス）の 3 種類です。

## 現在の実装状況

### レンダラーと DANGO DEFENSE

- [x] ウィンドウの生成、Direct3D 12 デバイスの初期化
- [x] コマンドリスト / コマンドキュー / スワップチェーンによる画面クリア
- [x] リソースバリアによる状態遷移
- [x] 頂点バッファ・インデックスバッファを用いた四角形の描画
- [x] ルートシグネチャ、ディスクリプタヒープ、シェーダーリソースビューによるテクスチャの貼り付け
- [x] 画像ファイルの読み込み（DirectXTex）
- [x] 定数バッファによる座標変換
- [x] 深度バッファ
- [x] PMD モデルの読み込みと描画（マテリアル、スフィアマップ、トゥーンテクスチャ）
- [x] VMD モーションの再生（キーフレーム補間、ベジェ曲線による補間）
- [x] クラス分割（Application / Dx12Wrapper / PMDRenderer / PMDActor）
- [x] glTF(.glb) モデルの読み込みと描画（cgltf、埋め込みテクスチャ、アルファブレンド）
- [x] glTF のスキニング（ノード階層、逆バインド行列、4 ボーンブレンド）
- [x] glTF のアニメーション（線形補間、ループ再生）
- [x] トゥーンシェーダー（ハーフランバートの階調量子化）
- [x] 輪郭線の描画（法線方向への押し出しによる背面法、O キーで切り替え）
- [x] Dear ImGui によるデバッグ UI
- [x] デルタタイムによるフレームレート非依存の更新（GameTimer、タイムスケール、VSync の切り替え）
- [x] ワールド行列のモデルごとの管理（位置・向き・拡大率をアクターが持つ）
- [x] 入力の管理（「押している間」と「押した瞬間」の区別、マウスの移動量）
- [x] キャラクターの移動（カメラ基準の移動方向、進行方向への旋回、速度に応じたアニメーションの切り替え）
- [x] 三人称カメラ（対象への追従、マウスでの回り込み）
- [x] 地面の描画（ルートディスクリプタによる定数バッファの受け渡し、ピクセルシェーダーでの格子模様）
- [x] アニメーションのブレンド（2 本を同時にサンプリングしてクロスフェード、回転は球面線形補間）
- [x] マルチパスレンダリング（オフスクリーンのテクスチャへ描画し、画面いっぱいの板ポリで転送）
- [x] シャドウマップによる影（光源から見た深度テクスチャ、比較サンプラーによる PCF、プレイヤーへの追従）
- [x] モデルとアクターの分離（頂点・テクスチャ・アニメーションのデータを共有し、位置と再生状態は 1 体ごとに保持）
- [x] 重力とジャンプ（速度による移動、接地判定、到達したい高さから初速を求める）
- [x] 当たり判定（球同士の交差判定、水平方向への押し戻し、押されにくさの重み付け）
- [x] 敵の追跡 AI（状態遷移による待機 / 追跡の切り替え、ヒステリシスによる検知範囲）
- [x] 攻撃と体力（アクティブフレームのある攻撃判定、多段ヒットの防止、ノックバック、無敵時間）
- [x] ゲームの流れ（タイトル → プレイ → クリア / ゲームオーバー、リスタート）
- [x] ステージの足場（ルート定数で箱ごとの行列を渡して描画、影の投下、AABB との当たり判定）
- [x] 接地判定と押し戻しの分離（足元の真下から床の高さを求め、横方向は円と長方形で押し戻す）
- [x] 影と陰影の計算の共通化（法線による遮蔽の判定、バイアスをメートル指定して正射影の深度へ換算）
- [x] キャラクターが影を受ける（アクターごとのヒープにシャドウマップのビューを作成、ノーマルオフセットによるアクネ対策）
- [x] シャドウマップの品質向上（3×3 PCF、光源のテクセル単位スナップによるちらつき防止）
- [x] 敵のオブジェクトプール（実行中にリソースを確保しない使い回し）と、時間経過で間隔が縮むスポーン
- [x] 防衛対象（王）と、ヘイトによる標的の切り替え（攻撃されると一定時間プレイヤーを狙う）
- [x] 障害物の回避（進めていないことを検知して横へ逸れる）と、めり込みからの強制脱出
- [x] スコアの集計と結果画面、ゲームバランスの調整値の一元管理
- [x] レンダラーの切り出し（静的ライブラリ化。ゲーム側への依存を 0 にし、他のゲームへ持ち出せる形へ）

### ANTS COMMANDER

切り出したレンダラーの上に、2 本目として制作したものです。描画側で足したのは最初の 2 項目だけで、残りはゲーム側の実装です。

- [x] 地面への円の描画（1 回のインスタンス描画でまとめ、半径・色・輪の太さをインスタンスごとに指定）
- [x] 画像ファイルのスプライト描画（`MakeSRGB` で sRGB の往復を揃え、タイトル画面の背景に使用）
- [x] 画面座標から地面への変換（レイと平面の交差によるマウスカーソルの位置の算出）
- [x] 見下ろし固定カメラと、画角から逆算したステージ寸法
- [x] ユニットの群れ制御（召喚、範囲選択、指示先への誘導と散開、持ち場での待機）
- [x] 味方の自動戦闘（索敵範囲による標的の取得、持ち場からの引き離され過ぎの抑制）
- [x] 攻撃の予兆（判定の出る位置と時刻を円の拡大で先に見せ、指示を出す時間をつくる）
- [x] 攻撃アニメーションと判定のタイミング合わせ（予兆の完了から逆算して振りを開始する）
- [x] 敵の種類ごとの差分をテーブルで管理（体力・速度・攻撃の種類をデータで切り替え、プールを種類ごとに分割してモデルを使い分ける）
- [x] 複数の攻撃の切り替え（ハチの遠投と噛みつき。1 回ぶんの攻撃の値を構造体にまとめ、実行中の攻撃を参照で指す）
- [x] ラン構成（全 3 ステージ、ステージ間の報酬選択、ステージをまたいで持ち越す在庫）
- [x] タイトル画面と操作説明（自作のスプライトとフォントアトラスで描画）
- [x] 調整値の一元管理と、実行中に全項目を変更できるデバッグパネル（乱数の種を固定して同じ展開を再現）

## 構成

レンダラー部分は静的ライブラリ `DangoRenderer.lib` として分けてあり、`Renderer/` フォルダ単位で別のゲームへ持っていけます。

```
DirectX12Renderer/
├─ Renderer/              ← レンダラー（静的ライブラリ）
│   ├─ Core/ Model/ 2D/ Prim/ Platform/ Debug/
│   ├─ Shaders/           ← レンダラーが使うシェーダー 22 本
│   └─ External/          ← cgltf / Dear ImGui
├─ DirectX12Renderer/     ← DANGO DEFENSE（exe）
│   ├─ Game/ Legacy/
│   ├─ Model/             ← .glb（2 本のゲームが共有している）
│   └─ Shaders/           ← ゲーム固有のシェーダー 7 本
└─ AntsCommander/         ← ANTS COMMANDER（exe）
    ├─ Design/            ← 企画・仕様・クラス設計
    └─ Image/             ← タイトル画面の背景
```

ソリューションには 3 つのプロジェクトが入っています（`DangoRenderer` / `DirectX12Renderer` / `AntsCommander`）。ゲーム 2 本はどちらも `DangoRenderer.lib` を参照し、**ゲーム側のヘッダはレンダラーから 1 つも include していません**。

ANTS COMMANDER は固有のシェーダーを持たず、`Renderer/Shaders/` だけで動いています。モデルは `DirectX12Renderer/Model/` を共有しています。

レンダラー側の使い方・ルートシグネチャの規約・組み込み手順は [Renderer/README.md](Renderer/README.md) にまとめています。

## 遊び方

### DANGO DEFENSE

中央の王が倒されるとゲームオーバーです。生存時間と討伐数がスコアになります。ステージには壁と足場があり、ジャンプで登れます。

| 操作 | 動作 |
|---|---|
| `Space`（タイトル） | ゲーム開始 |
| `W` / `A` / `S` / `D` | カメラから見た方向へ移動 |
| `Shift`（押しながら） | 走る |
| `Space` | ジャンプ |
| マウス左クリック | 攻撃（2 回当てるとアリを倒せる） |
| マウス右ドラッグ | カメラを回り込ませる |
| `ESC` | ポーズ / 再開 |
| `R`（結果画面） | リスタート |
| `F1` | デバッグ UI の表示 / 非表示 |

アリは王へ一直線に向かいますが、攻撃すると一定時間プレイヤーを狙ってきます。引き付けて倒すか、王の前で迎え撃つかが判断どころです。

プレイヤーと敵は同じモデルのデータを共有し、位置とアニメーションの再生状態だけを個別に持っています。

### ANTS COMMANDER

敵の足元に赤い円が広がったら、その範囲にいる味方を外へ逃がします。アリは倒されると戻ってこないため、残りの在庫が 0 になると召喚できなくなります。

| 操作 | 動作 |
|---|---|
| `Space`（タイトル） | ゲーム開始 |
| `W` / `A` / `S` / `D` | 移動（攻撃は自動） |
| マウス左クリック | アリを召喚する（プレイヤーから 8 m 以内） |
| マウス右ドラッグ | なぞってアリを選択 → 離した場所へ誘導 |
| `Q`（押しながら） | 選択円の中のアリを待機 / 解除 |
| `Shift` + ホイール | 選択円の大きさ（3 段階） |
| `1` / `2` / `3`（報酬画面） | 報酬を選んで次のステージへ |
| `R`（結果画面） | 最初からやり直す |
| `E` | （デバッグ）カーソルの位置に敵を出す |
| `F1` | デバッグ UI の表示 / 非表示 |
| `ESC` | 終了 |

プレイヤーの攻撃は 3 秒に 1 ダメージしかなく、敵の体力は 5（ボスは 30）です。自分で倒しきることはできないので、**敵を釣って歩き、味方を当てて、範囲攻撃から引き剥がす**のが基本の流れになります。

## デバッグ UI

以下は DANGO DEFENSE のものです。ANTS COMMANDER にも `F1` で開く同様のパネルがあり（既定では非表示）、敵・味方・召喚・報酬の調整値をすべて実行中に変更できます。

Dear ImGui でデバッグ用の表示を 2 つ出しています。**ゲーム中の文字には ImGui を使っていません**（自作のスプライトバッチとフォントアトラスで描いています）。

| ウィンドウ | 表示 |
|---|---|
| `Debug` | `F1` で表示 / 非表示。**Debug 構成では既定で表示、Release 構成では非表示** |
| `Profile`（画面右上） | 常に表示。入力を受け取らない軽量なオーバーレイ |

ImGui の入力欄にフォーカスがある間は、ゲームのキー操作は無効になります。

### `Debug` ウィンドウ

上から順に、以下を確認・変更できます。

| 項目 | 内容 |
|---|---|
| FPS / dt | フレームレートと、1 フレームの経過時間 |
| Time Scale | ゲーム内時間の倍率（0 で一時停止、0.5 でスロー。0〜3） |
| 1920 x 1080 / 1280 x 720 / Fullscreen | 表示モードの切り替え。UI とフォントの大きさも追従する |
| Profile (ms) | GPU wait / AI / Collision / Anim / Record の内訳 |
| Enemies | 生存数と上限、描画数、カスケードごとの影の描画数、討伐数、生存時間 |
| VSync | 垂直同期の切り替え（切るとフレームレートの上限が外れる） |
| **Balance** | |
| Spawn Interval | スポーン間隔の倍率（大きいほどアリが来ない） |
| Ant Speed | アリの移動速度の倍率 |
| Enemy Limit | 同時に存在できるアリの数（上限はプールの大きさ） |
| King HP | 王の最大 HP（**リスタートから反映**） |
| **Light** | |
| Azimuth / Elevation | 光源の向き（方位角と仰角）。影の向きと長さが変わる |
| Shadow Area Scale | 影を落とす範囲の**倍率**。狭めるほど影が精細になる |
| **Camera** | |
| Distance / Height | 三人称カメラの距離と高さ |
| **Transform** | |
| Position / Rotation Y | プレイヤーの位置と向き |
| **Character** | |
| Grounded / VelocityY | 接地しているかと、垂直方向の速度 |
| Walk Speed / Run Speed | 歩く速さと走る速さ（m/秒） |
| Jump Height / Gravity | ジャンプの到達高さと重力の強さ |
| Outline | 輪郭線の表示 / 非表示 |
| Anim / Blend | 再生中のアニメーション名と、クロスフェードの進み具合（0 → 1） |
| **Collision** | |
| Radius | プレイヤーの当たり判定の球の半径 |
| Input drops | 入力の取りこぼしを検出した回数（調査用に残してあります） |
| Dist to #1 | プレイヤーと王の距離と、半径の合計 |
| **King** | |
| HP / King Scale | 王の体力と拡大率（半径は拡大率に連動） |

### `Profile` ウィンドウ

1 フレームの内訳を常に表示します。**GPU 側はタイムスタンプクエリで実測した値**です。

```
640.2 FPS (1.56 ms)
GPU wait 0.036 / CPU 1.385
GPU 1.453 = Shadow 0.610 + Scene 0.772 + Pera 0.071
AI 0.112  Col 0.138
  Ground 0.021  Move 0.034  Stage1 0.012
Anim 0.286 = Sample 0.081 + Bone 0.142 + Inst 0.063
  Pairs 0.286 (Build 0.094 + Test 0.192)  Stage2 0.008  Unstuck 0.003
Frames in flight 2  ShadowMap 2048  BufferCount 3
```

上の数値はアリ 500 体、Release 構成・VSync オフでの実測です。

## 動作環境

| 項目 | 内容 |
|---|---|
| OS | Windows 10 / 11 |
| IDE | Visual Studio 2026（プラットフォームツールセット v145） |
| C++ | C++20 |
| プラットフォーム | x64 |

## モデルファイルの指定方法

どちらのゲームも `Application.cpp` の先頭付近（無名名前空間）で指定しています。

**DANGO DEFENSE**（`DirectX12Renderer/Game/Application.cpp`）

| 定数 | 既定値 | 用途 |
|---|---|---|
| `PlayerModelPath` | `Model/DangoGirl.glb` | プレイヤー |
| `KingModelPath` | `Model/dangomushi.glb` | 王（防衛対象） |
| `AntModelPath` | `Model/Ant.glb` | 敵 |

**ANTS COMMANDER**（`AntsCommander/Application.cpp`）

モデルは DANGO DEFENSE 側のフォルダを参照しています。

| 定数 | 既定値 | 用途 |
|---|---|---|
| `player_model_path` | `../DirectX12Renderer/Model/AntGirl.glb` | プレイヤー |
| `ally_model_path` | `../DirectX12Renderer/Model/Ant.glb` | 味方（アリ） |
| `brute_model_path` | `../DirectX12Renderer/Model/pillbug.glb` | 敵・ダンゴムシ |
| `spitter_model_path` | `../DirectX12Renderer/Model/hornet.glb` | 敵・ハチ |
| `boss_model_path` | `../DirectX12Renderer/Model/mantis.glb` | 敵・カマキリ（ボス） |

PMD モデルと VMD モーションの描画は、現在は行っていません（`PMDActor` を生成していないため）。書籍で学んだ記録としてコードは残してあります。

## ビルド方法

このプロジェクトは [DirectXTex](https://github.com/microsoft/DirectXTex) に依存しています。ライブラリのパスは**相対パスで指定している**ため、以下のように本リポジトリと同じ階層に配置してください。

```
任意のフォルダ/
├─ DirectX12Renderer/     ← 本リポジトリ
└─ DirectXTex/            ← DirectXTex をクローンして配置
```

1. DirectXTex をクローンする

   ```
   git clone https://github.com/microsoft/DirectXTex.git
   ```

2. `DirectXTex/DirectXTex_Desktop_2026.slnx` を開き、使用する構成（Debug / Release、x64）でビルドする
   - `DirectXTex/DirectXTex/Bin/Desktop_2026/<Platform>/<Configuration>/DirectXTex.lib` が生成されます

3. `DirectX12Renderer.slnx` を開き、DirectXTex と**同じ構成**でビルドする
   - 遊びたいほうのゲーム（`DirectX12Renderer` = DANGO DEFENSE / `AntsCommander` = ANTS COMMANDER）を**スタートアップ プロジェクトに設定**してください。`DangoRenderer` は静的ライブラリなので単体では起動しません

> [!NOTE]
> DirectXTex 側と本プロジェクト側で構成（Debug / Release）が食い違うとリンクエラーになります。参照するライブラリのパスは `$(Platform)\$(Configuration)` で解決しているため、両者を揃えてビルドしてください。

### 注意事項

シェーダーを実行時に `D3DCompileFromFile` でコンパイルし、モデルも相対パスで読み込みます。そのため、**作業ディレクトリがプロジェクトフォルダになっていないと、どちらも見つかりません**。

Visual Studio から実行する場合は作業ディレクトリが `$(ProjectDir)` になるため、そのまま動きます。exe を直接起動する場合は、以下を exe と同じ場所に並べてください。

```
DirectX12Renderer.exe
Shaders/     ← *.hlsl / *.hlsli 一式（29 本）
Model/       ← *.glb
```

開発時はシェーダーが `DirectX12Renderer/Shaders/`（7 本）と `Renderer/Shaders/`（22 本）に分かれていますが、**配布するときは 1 つのフォルダにまとめて置けます**。`Shaders/` → `../Renderer/Shaders/` の順に探し、`#include` も同じ順で解決するためです。

ANTS COMMANDER も同じ仕組みですが、固有のシェーダーを持たないため `Renderer/Shaders/`（22 本）だけで足ります。あわせて `Image/title.png`（タイトル画面の背景）が必要です。

とくに **`Model/` の配置**にご注意ください。以下が読み込めないと起動に失敗します。

| ファイル | 用途 | DANGO | ANTS |
|---|---|:-:|:-:|
| `Model/DangoGirl.glb` | プレイヤー（DANGO） | ○ | |
| `Model/dangomushi.glb` | 王（防衛対象） | ○ | |
| `Model/Ant.glb` | DANGO では敵、ANTS では味方 | ○ | ○ |
| `Model/AntGirl.glb` | プレイヤー（ANTS） | | ○ |
| `Model/pillbug.glb` | 敵・ダンゴムシ | | ○ |
| `Model/hornet.glb` | 敵・ハチ | | ○ |
| `Model/mantis.glb` | 敵・カマキリ（ボス） | | ○ |

ANTS COMMANDER は `Model/` を `../DirectX12Renderer/Model/` として参照します。exe を直接起動する場合は、モデルのパスを書き換えるか、同じ相対位置にフォルダを並べてください。

## アセットの入手

本リポジトリには、再配布が許可されていないサードパーティのアセットを含めていません。PMD モデルを描画するには、以下を各自で用意して配置してください。

| 配置先 | 内容 | 入手元 |
|---|---|---|
| `DirectX12Renderer/Model/` | PMD モデルと付随テクスチャ | [MikuMikuDance](https://sites.google.com/view/vpvp/) 同梱の `UserFile/Model/` |
| `DirectX12Renderer/toon/` | `toon01.bmp` 〜 `toon10.bmp` | MikuMikuDance 同梱の `Data/` |
| `DirectX12Renderer/motion/` | VMD モーション | 書籍「DirectX12の魔導書」サンプルデータ（[boxerprogrammer/directx12_samples](https://github.com/boxerprogrammer/directx12_samples)） |

いずれも各配布元の利用規約に従って入手・利用してください。

`Model/` の `.glb` は本リポジトリ作者が Blender / Substance Painter で制作した自作モデルで、リポジトリに含まれています。各自で用意する必要はありません。利用条件は「[ライセンス](#ライセンス)」を参照してください。

### モデルのクレジット

動作確認に使用している「初音ミク」モデルのクレジットは以下のとおりです。

```
PolyMo用モデルデータ：初音ミク ver.1.3
(物理演算対応モデル)

モデリング  ：あにまさ氏
データ変換  ：京 秋人氏
Copyright   ：CRYPTON FUTURE MEDIA, INC
```

キャラクター「初音ミク」はクリプトン・フューチャー・メディア株式会社の著作物であり、
[ピアプロ・キャラクター・ライセンス](https://piapro.jp/license/pcl/summary)に基づく非営利の利用となります。

## ライセンス

本リポジトリは、**ソースコード**と**同梱の 3D モデル**で条件が異なります。

### ソースコード

MIT License です。詳細は [LICENSE](LICENSE) を参照してください。

```
Copyright (c) 2026 Shiny-Sunset
```

### 同梱の 3D モデル（自作モデル）

以下は本リポジトリ作者が Blender / Substance Painter で制作した著作物です。**MIT License の対象外**です。

```
Model/DangoGirl.glb     Model/AntGirl.glb
Model/Ant.glb           Model/pillbug.glb
Model/dangomushi.glb    Model/hornet.glb
                        Model/mantis.glb
```

`AntsCommander/Image/title.png`（タイトル画面の背景。上記のモデルを Blender でレンダリングしたもの）も同様です。

ゲームを動かすために同梱しているものであり、**転載・再配布・改変はご遠慮ください**。

## サードパーティライセンス

本プロジェクトは以下のライブラリを使用しています。ライセンス全文は [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt) を参照してください。

| ライブラリ | ライセンス | 著作権表示 |
|---|---|---|
| [DirectXTex](https://github.com/microsoft/DirectXTex) | MIT License | Copyright (c) Microsoft Corporation. |
| [cgltf](https://github.com/jkuhlmann/cgltf) | MIT License | Copyright (c) 2018-2021 Johannes Kuhlmann |
| [Dear ImGui](https://github.com/ocornut/imgui) | MIT License | Copyright (c) 2014-2026 Omar Cornut |

cgltf は `Renderer/External/cgltf.h`、Dear ImGui は `Renderer/External/imgui/` として同梱しています。
