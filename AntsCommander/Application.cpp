#include "Application.h"
#include "Dx12Wrapper.h"
#include "FontAtlas.h"
#include "SpriteRenderer.h"
#include "GltfModel.h"
#include "GltfActor.h"
#include "GltfRenderer.h"
#include "CharacterController.h"
#include "Player.h"
#include "AllyPool.h"
#include "Summoner.h"
#include "Selection.h"
#include "Enemy.h"
#include "EnemyPool.h"
#include "UnitMotion.h"
#include "DebugUI.h"
#include "imgui_impl_win32.h"
#include "imgui.h"
#include "Ground.h"
#include "GroundCircle.h"
#include "Pera.h"
#include "Util.h"
#include "ShadowConfig.h"
#include "Picking.h"
#include <tchar.h>
#include <iostream>
#include <algorithm>

// imgui_impl_win32.h では意図的にコメントアウトされているため、自分で宣言する
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace
{
	constexpr int window_width = 1920;
	constexpr int window_height = 1080;

	// 読み込むモデル
	const char* const player_model_path = "../DirectX12Renderer/Model/AntGirl.glb";
	const char* const ally_model_path = "../DirectX12Renderer/Model/Ant.glb";

	const char* const brute_model_path = "../DirectX12Renderer/Model/pillbug.glb";
	const char* const spitter_model_path = "../DirectX12Renderer/Model/hornet.glb";
	const char* const boss_model_path = "../DirectX12Renderer/Model/mantis.glb";

	LRESULT WindowProcedure(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam)
	{
		// ImGui が処理したメッセージはここで終わる
		if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam))
		{
			return true;
		}

		// ウィンドウが破棄されたら呼ばれる
		if (msg == WM_DESTROY)
		{
			PostQuitMessage(0);
			return 0;
		}

		if (msg == WM_SIZE && wparam != SIZE_MINIMIZED)
		{
			Application::Instance().OnResize(LOWORD(lparam), HIWORD(lparam));
			return 0;
		}

		if (msg == WM_MOUSEWHEEL)
		{
			// 上位ワードが回転量。符号付きなので GET_WHEEL_DELTA_WPARAM を通す
			Application::Instance().InputRef().OnMouseWheel(GET_WHEEL_DELTA_WPARAM(wparam));
			return 0;
		}
		return DefWindowProc(hwnd, msg, wparam, lparam);
	}

	enum : UINT { FontSmall = 0, FontLarge = 1 };
	struct HelpLine { const wchar_t* key; const wchar_t* text; };

	constexpr HelpLine kHelp[] = {
		{ L"左クリック",        L"アリを召喚する" },
		{ L"右ドラッグ",        L"なぞってアリを選択 → 離した場所へ誘導" },
		{ L"Q（押している間）", L"選択円の中のアリを待機 / 解除" },
		{ L"Shift + ホイール",  L"選択円の大きさ" },
		{ L"WASD",              L"移動（攻撃は自動）" },
		{ L"1 / 2 / 3",         L"報酬を選ぶ" },
		{ L"R",                 L"やり直す" },
	};
	const wchar_t* const kTitle = L"ANTS COMMANDER";
	const wchar_t* const kPrompt = L"Space で開始";

	std::string ToUtf8(const wchar_t* s)
	{
		const int n = WideCharToMultiByte(CP_UTF8, 0, s, -1, nullptr, 0, nullptr, nullptr);
		if (n <= 1) return {};
		std::string out(static_cast<size_t>(n) - 1, '\0');   // n は終端ぶんを含む
		WideCharToMultiByte(CP_UTF8, 0, s, -1, out.data(), n, nullptr, nullptr);
		return out;
	}
}

static std::wstring BuildCharset()
{
	std::wstring s;

	// ASCII の印字可能文字。数字と記号は swprintf_s でいつでも出てくるので全部入れる
	for (wchar_t c = L' '; c <= L'~'; ++c) s += c;

	s += L"敵味方残召喚でリスタートステージ次のへ最初から報酬を選ぶアリ出撃";
	s += kPrompt;

	for (const auto& h : kHelp) { s += h.key; s += h.text; }

	// ★★ 報酬の文字は表から集める。手で並べると、表に足したとき必ず忘れる
	//   アトラスは重複を std::unique で消すので、まとめて足してよい
	for (size_t i = 0; i < Reward::Count(); ++i)
	{
		s += Reward::Name(i);
		s += Reward::Detail(i);
	}
	// 重複を消す。アトラスを無駄に埋めないため
	std::sort(s.begin(), s.end());
	s.erase(std::unique(s.begin(), s.end()), s.end());

	return s;
}

Application& Application::Instance()
{
	// 関数ローカル static の初期化は C++11 以降スレッドセーフ
	static Application instance;
	return instance;
}

SIZE Application::GetWindowSize() const
{
	SIZE ret;
	ret.cx = window_width;
	ret.cy = window_height;
	return ret;
}

bool Application::CreateGameWindow()
{
	_windowClass.cbSize = sizeof(WNDCLASSEX);
	_windowClass.lpfnWndProc = (WNDPROC)WindowProcedure; // コールバック関数の指定
	_windowClass.lpszClassName = _T("AntsCommander"); // アプリケーションクラス名
	_windowClass.hInstance = GetModuleHandle(nullptr); // ハンドルの取得

	RegisterClassEx(&_windowClass); // アプリケーションクラス(ウィンドウクラスの指定をOSに伝える)

	RECT wrc = { 0, 0, window_width, window_height }; // ウィンドウサイズを決める

	// 関数を使ってウィンドウサイズのサイズを補正する
	AdjustWindowRect(&wrc, WS_OVERLAPPEDWINDOW, false);

	// ウィンドウオブジェクトの作成
	_hwnd = CreateWindow(_windowClass.lpszClassName, // クラス名指定
		_T("Ants Commander"),	// タイトルバーの文字
		WS_OVERLAPPEDWINDOW,	// タイトルバーと境界線のあるウィンドウ
		CW_USEDEFAULT,			// 表示x座標はOSにお任せ
		CW_USEDEFAULT,			// 表示y座標はOSにお任せ
		wrc.right - wrc.left,	// ウィンドウ幅
		wrc.bottom - wrc.top,	// ウィンドウ高
		nullptr,				// 親ウィンドウハンドル
		nullptr,				// メニューハンドル
		_windowClass.hInstance,	// 呼び出しアプリケーションハンドル
		nullptr);				// 追加パラメーター

	if (_hwnd == nullptr)
	{
		std::cout << "CreateWindow is Failed" << std::endl;
		return false;
	}

	_savedStyle = GetWindowLongPtr(_hwnd, GWL_STYLE);

	SetClientSize(window_width, window_height);

	return true;
}

void Application::ApplyDisplayMode(DisplayMode mode)
{
	const bool wasFullscreen = (_displayMode == DisplayMode::Fullscreen);

	if (mode == DisplayMode::Fullscreen)
	{
		if (!wasFullscreen)
		{
			_savedStyle = GetWindowLongPtr(_hwnd, GWL_STYLE);
			GetWindowRect(_hwnd, &_savedRect);
		}

		MONITORINFO mi = { sizeof(mi) };
		GetMonitorInfo(MonitorFromWindow(_hwnd, MONITOR_DEFAULTTONEAREST), &mi);

		// rcWork ではなく rcMonitor。rcWork はタスクバーを除いた範囲
		SetWindowLongPtr(_hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
		SetWindowPos(_hwnd, HWND_TOP,
			mi.rcMonitor.left, mi.rcMonitor.top,
			mi.rcMonitor.right - mi.rcMonitor.left,
			mi.rcMonitor.bottom - mi.rcMonitor.top,
			SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
	}
	else
	{
		const int w = (mode == DisplayMode::Windowed1080) ? 1920 : 1280;
		const int h = (mode == DisplayMode::Windowed1080) ? 1080 : 720;

		const LONG_PTR style = _savedStyle | WS_VISIBLE;
		SetWindowLongPtr(_hwnd, GWL_STYLE, style);

		RECT r = { 0, 0, w, h };
		AdjustWindowRectExForDpi(&r, static_cast<DWORD>(_savedStyle), FALSE, 0,
			GetDpiForWindow(_hwnd));

		// フルスクリーンから戻るときだけ元の位置へ
		// ウィンドウ同士の切り替えでは動かさない
		const UINT flags = SWP_NOZORDER | SWP_FRAMECHANGED
			| (wasFullscreen ? 0 : SWP_NOMOVE);
		SetWindowPos(_hwnd, nullptr, _savedRect.left, _savedRect.top,
			r.right - r.left, r.bottom - r.top, flags);
	}
	_displayMode = mode;
}

void Application::SetClientSize(int w, int h)
{
	const DWORD style = static_cast<DWORD>(GetWindowLongPtr(_hwnd, GWL_STYLE));
	RECT r = { 0, 0, w, h };

	// DPI 対応を入れたので AdjustWindowRect ではなく ForDpi
	// 前者はシステム DPI 基準なので、拡大率の違うモニタで枠のぶんがずれる
	AdjustWindowRectExForDpi(&r, style, FALSE, 0, GetDpiForWindow(_hwnd));

	SetWindowPos(_hwnd, nullptr, 0, 0, r.right - r.left, r.bottom - r.top,
		SWP_NOMOVE | SWP_NOZORDER);
}

void Application::OnResize(int w, int h)
{
	if (_dx12 == nullptr || _ui == nullptr || _debugUI == nullptr) return;
	_dx12->Resize(w, h);

	_uiScale = h / 1080.0f;
	ImGui::GetStyle().FontScaleMain = 1.5f * _uiScale;

	const int s = static_cast<int>(28 * _uiScale);
	const int l = static_cast<int>(64 * _uiScale);
	if (s != _fontSmallPx)      // 同じサイズなら焼き直さない
	{
		_fontSmallPx = s;
		_fontLargePx = l;
		if (_fontSmall->Build(L"Meiryo", s, BuildCharset())
			&& _fontLarge->Build(L"Meiryo", l, BuildCharset(), 2048))
		{
			_ui->RefreshFontViews();   // 両方焼けてから SRV を作り直す
		}
	}
}

bool Application::Init()
{
	// シェーダーを探す順番。ゲーム側 → レンダラー側
	// レンダラーは Renderer/ フォルダごと別のゲームへ持っていけるように、
	// 自分のシェーダーを自分のフォルダに置いている
	SetShaderDirectories({ L"Shaders/", L"../Renderer/Shaders/" });

	auto result = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
	if (FAILED(result))
	{
		std::cout << "CoInitializeEx is Failed" << std::endl;
		return false;
	}

	if (!CreateGameWindow()) return false;

	// ウィンドウ表示
	// 読み込み処理より前に出しておくことで、初期化に失敗したときに
	// 「ウィンドウすら出ない」ではなく「ウィンドウは出たが描画されない」となり、
	// どこで失敗したかの切り分けがしやすくなる
	ShowWindow(_hwnd, SW_SHOW);

	// -- DirectX12 の初期化 --
	_dx12 = std::make_unique<Dx12Wrapper>();
	if (!_dx12->Init(_hwnd, window_width, window_height)) return false;

	// -- フォント --
	_fontSmall = std::make_unique<FontAtlas>(*_dx12);
	if (!_fontSmall->Build(L"Meiryo", 28, BuildCharset())) return false;
	_fonts.push_back(_fontSmall.get());

	_fontLarge = std::make_unique<FontAtlas>(*_dx12);
	if (!_fontLarge->Build(L"Meiryo", 64, BuildCharset(), 2048)) return false;
	_fonts.push_back(_fontLarge.get());

	// -- UI --（SRV がフォントのテクスチャを指すので、Build のあとで作る）
	_ui = std::make_unique<SpriteRenderer>(*_dx12, _fonts);
	if (!_ui->Init()) return false;

	auto* titleTex = _dx12->GetTextureByPath("Image/title.png");
	if (titleTex) _titleImageSlot = _ui->AddImage(titleTex);

	// -- デバッグ UI --
	_debugUI = std::make_unique<DebugUI>(*_dx12);
	if (!_debugUI->Init(_hwnd)) return false;

	// -- 描画パイプラインの作成 --
	_gltfRenderer = std::make_unique<GltfRenderer>(*_dx12);
	if (!_gltfRenderer->Init()) return false;

	// -- 地面の作成 --
	// 影のカスケードを少し広げる
	// カスケード 2 は光源方向に垂直な 60m 四方の箱で、ステージ 49.5 x 38 m の
	// 奥の 2 隅が光源空間で中心から 30.9m になり、箱（半分で 30m）から 1m ほど出る
	// はみ出すとシャドウマップの外を引いて、隅に筋が出る
	// 1.2 倍なら 72m 四方（半分で 36m）に収まる。テクセルは 2.9cm -> 3.5cm
	_dx12->SetShadowAreaScale(1.2f);

	_ground = std::make_unique<Ground>(*_dx12);
	if (!_ground->Init()) return false;

	_groundCircle = std::make_unique<GroundCircle>(*_dx12);
	if (!_groundCircle->Init()) return false;

	// -- マルチパスレンダリング用の板ポリの作成 --
	_pera = std::make_unique<Pera>(*_dx12);
	if (!_pera->Init()) return false;

	// -- モデルの読み込み --
	_modelGirl = std::make_unique<GltfModel>(*_dx12);
	if (!_modelGirl->Init(player_model_path)) return false;
	_modelAnt = std::make_unique<GltfModel>(*_dx12);
	if (!_modelAnt->Init(ally_model_path)) return false;

	_modelPillbug = std::make_unique<GltfModel>(*_dx12);
	if (!_modelPillbug->Init(brute_model_path)) return false;
	_modelHornet = std::make_unique<GltfModel>(*_dx12);
	if (!_modelHornet->Init(spitter_model_path)) return false;
	_modelMantis = std::make_unique<GltfModel>(*_dx12);
	if (!_modelMantis->Init(boss_model_path)) return false;


	_playerActor = std::make_unique<GltfActor>(*_dx12, *_gltfRenderer, *_modelGirl);
	if (!_playerActor->Init()) return false;

	_playerActor->PlayAnimation("Idle");

	_playerController = std::make_unique<CharacterController>(*_playerActor);
	_playerController->SetRadius(GameConfig::Character::Radius);
	_playerLogic = std::make_unique<Player>(*_playerActor, *_playerController);
	_playerLogic->Reset({ 0, 0, 0 });
	_allControllers.push_back(_playerController.get());

	_allyPool = std::make_unique<AllyPool>(*_dx12, *_gltfRenderer, *_modelAnt);
	if (!_allyPool->Init(GameConfig::Summon::Capacity)) return false;
	_allyPool->SetActiveLimit(GameConfig::Summon::InitialLimit);
	_allyPool->AppendControllers(_allControllers);
	_allyTargets.resize(_allyPool->Capacity());
	_summoner = std::make_unique<Summoner>();

	_selection = std::make_unique<Selection>();

	_enemyPool = std::make_unique<EnemyPool>(*_dx12, *_gltfRenderer,
		std::array<GltfModel*, EnemyKindCount>{ _modelPillbug.get(), _modelHornet.get(), _modelMantis.get() });
	_enemyPool->SetBaseSeed(_baseSeed);
	if (!_enemyPool->Init()) return false;
	_enemyPool->SetActiveLimit(_enemyPool->Capacity());
	_enemyPool->AppendControllers(_allControllers);
	_enemyTargets.resize(_enemyPool->Capacity());
	_enemyPool->ResetTunings();
	BeginRun();
	_gameState = GameState::Title;   // ★ BeginRun が Playing にするので、後から上書きする
	_resultTime = 0.0f;

	return true;
}

void Application::Run()
{
	// -- メッセージループ --
	MSG msg = {};

	_timer.Reset();
	while (true)
	{
		_dx12->BeginFrame();

		while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			TranslateMessage(&msg);
			DispatchMessage(&msg);
		}

		// アプリケーションが終わるときにmessageがWM_QUITになる
		if (msg.message == WM_QUIT)
		{
			break;
		}

		_input.Update(_hwnd);
		const float dt = _timer.Tick();

		if (_input.IsTriggered(VK_ESCAPE)) PostQuitMessage(0);

		// ★ Clear は Playing の外。結果画面でも BuildDebugUI の show ranges が
		//   Add を呼ぶので、毎フレーム空にしないと MaxCircles を越えて落ちる
		_groundCircle->Clear();

		// -- ゲームの更新 --
		if (_gameState == GameState::Playing)
		{
			for (size_t i = 0; i < _enemyPool->Size(); ++i)
			{
				Enemy* e = _enemyPool->At(i);
				const Sphere s = e->BodySphere();
				_enemyTargets[i] = { s.center, s.radius, _enemyPool->IsActive(i) && !e->IsDead() };
			}

			for (size_t i = 0; i < _allyPool->Size(); ++i)
			{
				const auto s = _allyPool->At(i)->BodySphere();
				_allyTargets[i] = { s.center, s.radius,
					_allyPool->IsActive(i) && !_allyPool->At(i)->IsDead() };
			}
			const Target playerTarget{ _playerController->BodySphere().center,
							   _playerController->Radius(), true };
			_enemyPool->Update(dt, playerTarget, _allyTargets.data(), _allyTargets.size());

			_playerLogic->Update(dt, _input, !_debugUI->WantCaptureKeyboard(), _enemyTargets.data(), _enemyTargets.size());
			_allyPool->Update(dt, _enemyTargets.data(), _enemyTargets.size());

			// ★ 固定カメラでも毎フレーム呼ぶこと（理由は下）
			// 距離と見下ろす角度から視点を作る
			const float pitch = DirectX::XMConvertToRadians(_cameraPitchDeg);
			_cameraEye = {
				_cameraTarget.x,
				_cameraTarget.y + sinf(pitch) * _cameraDistance,
				_cameraTarget.z - cosf(pitch) * _cameraDistance };

			// 近クリップ面も距離に合わせて押し出す。遠くから見るのに 0.1 のままだと
			// 深度の精度が手前に偏り、重なったものの前後がちらつく
			_dx12->SetCamera(_cameraEye, _cameraTarget,
				_cameraDistance * 0.5f, _cameraDistance * 2.0f + 50.0f,
				DirectX::XMConvertToRadians(_cameraFovDeg));
			_dx12->UpdateLightCamera(DirectX::XMFLOAT3{ 0.0f, 0.0f, 0.0f });

			_cursorOnGround = ScreenToGroundPlane(
				float(_input.MousePos().x), float(_input.MousePos().y),
				_dx12->WindowWidth(), _dx12->WindowHeight(),
				_dx12->ViewProj(), 0.0f, _cursorGround);

			_groundCircle->Add(_playerActor->Position(),
				GameConfig::Character::Radius * 1.6f, { 0.2f, 0.8f, 0.3f, 0.9f });

			_summoner->Update(dt, _input, !_debugUI->WantCaptureMouse(),
				_cursorGround, _cursorOnGround, _playerActor->Position(), *_allyPool);

			_selection->Update(_input, !_debugUI->WantCaptureMouse(),
				_cursorGround, _cursorOnGround, *_allyPool);

			//   押している間は円だけ出して、どこまで入るかを見てからカーソルを合わせ直せる（右ドラッグと同じ形）
			const bool standbyAiming = _input.IsPressed('Q') && !_debugUI->WantCaptureKeyboard();

			if (_input.IsReleased('Q') && !_debugUI->WantCaptureKeyboard())
				_selection->ToggleStandbyInCircle(*_allyPool, _cursorGround, _cursorOnGround);

			// デバッグ：E キーでカーソル位置に敵を出す
			if (_input.IsTriggered('E') && _cursorOnGround && !_debugUI->WantCaptureKeyboard())
				_enemyPool->Spawn(_cursorGround, static_cast<EnemyKind>(_debugSpawnKind));

			// -- カーソルの印 --
			const auto reject = _summoner->Test(_cursorGround, _cursorOnGround,
				_playerActor->Position(), *_allyPool);

			if (reject != Summoner::Reject::NotOnGround)
			{
				DirectX::XMFLOAT4 color = { 0.1f, 0.6f, 0.9f, 0.9f };   // 出せる＝水色
				float ringWidth = 0.18f;

				switch (reject)
				{
				case Summoner::Reject::OutOfStock:
				case Summoner::Reject::LimitReached:
				case Summoner::Reject::TooFar:
					color = { 0.9f, 0.1f, 0.1f, 0.9f };                 // 出せない＝赤
					break;

				case Summoner::Reject::Cooldown:
					// ★ 円盤 → 輪 へ細くなる。細くなりきった形が「撃てる」の形そのもの
					ringWidth = 0.18f + (1.0f - 0.18f) * _summoner->CooldownRemaining();
					break;

				default: break;
				}

				_groundCircle->Add(_cursorGround, GameConfig::Character::Radius * 2.0f,
					color, ringWidth);
			}

			// -- 選択円（押している間だけ）--
			if (_selection->IsActive())
			{
				_groundCircle->Add(_selection->Center(), _selection->Radius(),
					{ 0.9f, 0.8f, 0.2f, 0.35f }, 0.06f);   // 黄色の輪
			}

			// -- 選択されている味方の足元 --
			for (size_t i = 0; i < _allyPool->Size(); ++i)
			{
				if (!_allyPool->IsActive(i)) continue;
				if (!_selection->IsPicked(i)) continue;
				_groundCircle->Add(_allyPool->At(i)->BodySphere().center,
					GameConfig::Character::Radius * 1.8f,
					{ 0.9f, 0.8f, 0.2f, 0.9f }, 0.25f);
			}

			// -- 召喚可能範囲（プレイヤーの足元の薄い輪）--
			_groundCircle->Add(_playerActor->Position(), _summoner->Tuning().maxRange,
				{ 0.1f, 0.6f, 0.9f, 0.20f }, 0.03f);

			for (size_t i = 0; i < _enemyPool->Size(); ++i)
			{
				if (!_enemyPool->IsActive(i)) continue;
				Enemy* e = _enemyPool->At(i);
				if (!e->HasTelegraph()) continue;

				// ★ 境界の輪は最初から出しっぱなし。「どこまで来るか」を予兆の 1 フレーム目から見せる
				_groundCircle->Add(e->AttackCenter(), e->AreaRadius(),
					{ 0.9f, 0.1f, 0.1f, 0.35f }, 0.04f);

				// ★ 中身は中心から外へ育つ。「あとどれくらいか」が面積で分かる
				_groundCircle->Add(e->AttackCenter(), e->AreaRadius() * e->TelegraphRate(),
					{ 0.9f, 0.1f, 0.1f, 0.45f }, 1.0f);
			}

			for (size_t i = 0; i < _allyPool->Size(); ++i)
			{
				if (!_allyPool->IsActive(i)) continue;
				if (!_allyPool->At(i)->IsStandby()) continue;
				// ★ 地面が灰色（0.55, 0.55, 0.60）なので、灰色の輪は同化して見えない
				//   影で暗くなっても消えないよう、明度ではなく色相（紫）で差をつける
				//   紫は他で使っていない唯一の色相（緑＝プレイヤー、水色＝召喚可、赤＝予兆、黄＝選択）
				// ★ 選択印（黄色・半径 1.8・太さ 0.25）より内側・細めにして、重なっても両方読める
				_groundCircle->Add(_allyPool->At(i)->BodySphere().center,
					GameConfig::Character::Radius * 1.5f,
					{ 0.55f, 0.25f, 0.95f, 0.85f }, 0.2f);
			}

			if (_selection->IsActive() || (_input.IsPressed(VK_SHIFT) && _cursorOnGround))
			{
				const auto& c = _selection->IsActive() ? _selection->Center() : _cursorGround;
				_groundCircle->Add(c, _selection->Radius(), { 0.9f, 0.8f, 0.2f, 0.35f }, 0.06f);
			}

			// ★ 色は待機の輪と同じ紫にする。黄＝選択・紫＝待機が守られていれば、
			//   円を見ただけで「離したら何が起きるか」が分かる
			if (standbyAiming && _cursorOnGround)
				_groundCircle->Add(_cursorGround, _selection->Radius(),
					{ 0.55f, 0.25f, 0.95f, 0.35f }, 0.06f);

			for (auto& c : _allControllers) c->Update(dt);
			ResolveAttacks();
			ResolveCollisions();
			for (auto& c : _allControllers) ClampToStage(*c);
			if (_playerLogic->HP() <= 0)
			{
				_gameState = GameState::GameOver;
				_resultTime = 0.0f;
			}
			else if (RemainingEnemies() == 0)
			{
				if (_stageIndex + 1 >= GameConfig::Run::StageCount)
				{
					_gameState = GameState::RunCleared;
				}
				else
				{
					// ★★ 抽選はここで 1 回だけ。Update や描画の中で呼ぶと、
					//   3 択が 60 回 / 秒で入れ替わって選べない
					_offer = Reward::DrawOffer(_rewardRng);
					_gameState = GameState::Reward;
				}
				_resultTime = 0.0f;
			}
		}
		else
		{
			_resultTime += dt;
			if (_gameState == GameState::Title)
			{
				if (_input.IsTriggered(VK_SPACE)) { _gameState = GameState::Playing; _resultTime = 0.0f; }
			}
			else if (_resultTime > 0.8f)
			{
				if (_gameState == GameState::Reward)
				{
					for (int cat = 0; cat < RewardCategoryCount; ++cat)
					{
						if (!_input.IsTriggered('1' + cat)) continue;

						// ★★ 報酬を適用してから、次のステージを始める。
						//   逆にすると Player::Reset が古い maxHp で _hp を埋めるので、
						//   「体力 +1」を取った回だけ 1 減った状態で始まる
						ApplyReward(_offer[cat]);
						BeginStage(_stageIndex + 1);
						break;   // ★ BeginStage で _gameState と _stageIndex が変わる。必ず抜ける
					}
				}
				else if (_input.IsTriggered('R'))
				{
					switch (_gameState)
					{
					case GameState::StageCleared: BeginStage(_stageIndex + 1); break;
					case GameState::RunCleared:
					case GameState::GameOver:     BeginRun(); break;
					default: break;                                        // ★ Reward では R を無効にする
					}
				}
			}
		}

		_playerActor->Update(dt);
		_allyPool->UpdateActors(dt);
		_enemyPool->UpdateActors(dt);

		if (_input.IsTriggered(VK_F1)) _showDebugUI = !_showDebugUI;
		_debugUI->BeginFrame();
		if (_showDebugUI) BuildDebugUI();
		_debugUI->EndFrame();

		// -- 0 パス目：影 --
		_dx12->BeginShadowPass();
		for (UINT c = 0; c < ShadowConfig::CascadeCount; ++c)
		{
			_dx12->BeginCascade(c);
			_gltfRenderer->BeforeShadowDraw();
			_playerActor->DrawShadow();
			_allyPool->DrawShadow();
			_enemyPool->DrawShadow();
		}
		_dx12->EndShadowPass();

		// -- 1 パス目：シーンをオフスクリーンへ --
		_dx12->BeginOffscreenPass();
		_ground->Draw();
		_groundCircle->Draw();
		_gltfRenderer->BeforeDraw();
		_gltfRenderer->SetModelHeap(_playerActor->Model());
		_playerActor->Draw();
		_allyPool->Draw();
		_enemyPool->Draw();
		_dx12->EndOffscreenPass();

		// -- 2 パス目：画面へ --
		_dx12->BeginBackBufferPass();
		_pera->Draw();

		_ui->Begin();
		// ここに文字描画
		const float s = _uiScale;
		if (_gameState != GameState::Title)
		{
			// -- 左上：プレイヤーの体力 --
			_ui->FillRect(16 * s, 16 * s, 180 * s, 18 * s, { 0.1f, 0.1f, 0.1f, 0.6f });
			_ui->FillRect(16 * s, 16 * s, 180 * s * _playerLogic->HPRate(), 18 * s,
				{ 0.3f, 0.9f, 0.3f, 0.95f });

			// -- 右上：敵の残り数 --
			wchar_t buf[64];
			swprintf_s(buf, L"敵 %d", (int)RemainingEnemies());
			const float w = _ui->MeasureString(FontSmall, buf);
			_ui->DrawStringOutlined(FontSmall, _dx12->WindowWidth() - w - 16 * s, 16 * s,
				buf, { 1, 1, 1, 1 }, { 0, 0, 0, 1 });
			swprintf_s(buf, L"ステージ %d / %d", (int)_stageIndex + 1, (int)GameConfig::Run::StageCount);
			const float w2 = _ui->MeasureString(FontSmall, buf);
			_ui->DrawStringOutlined(FontSmall, _dx12->WindowWidth() - w2 - 16 * s, 16 * s + 28 * s,
				buf, { 1, 1, 1, 1 }, { 0, 0, 0, 1 });

			// -- 下中央：アリの待機数と同時出撃 --
			// ★ 待機数が主役。これが 0 になったらこのステージでは増やせない
			swprintf_s(buf, L"アリ %d    出撃 %d / %d",
				_summoner->Stock(),
				(int)_allyPool->ActiveCount(), (int)_allyPool->ActiveLimit());
			const DirectX::XMFLOAT4 stockColor = _summoner->Stock() > 0
				? DirectX::XMFLOAT4{ 1, 1, 1, 1 } : DirectX::XMFLOAT4{ 1.0f, 0.4f, 0.4f, 1.0f };
			_ui->DrawStringCentered(FontSmall, _dx12->WindowWidth() * 0.5f,
				_dx12->WindowHeight() - 56 * s, buf, stockColor);

			// 右上のステージ番号の下あたり、または上中央
			for (size_t i = 0; i < _enemyPool->Size(); ++i)
			{
				if (!_enemyPool->IsActive(i)) continue;
				if (_enemyPool->SlotKind(i) != EnemyKind::Boss) continue;   // ★ プールに聞く

				Enemy* e = _enemyPool->At(i);
				if (e->IsDead()) continue;

				const float w = 520 * s;
				const float x = _dx12->WindowWidth() * 0.5f - w * 0.5f;
				_ui->FillRect(x - 2 * s, 58 * s - 2 * s, w + 4 * s, 14 * s + 4 * s, { 0, 0, 0, 0.5f });
				_ui->FillRect(x, 58 * s, w * e->HPRate(), 14 * s, { 0.9f, 0.5f, 0.1f, 0.95f });
				break;
			}

			// -- 中央：結果 --
			if (_gameState != GameState::Playing)
			{
				const wchar_t* msg = nullptr;
				const wchar_t* msg2 = nullptr;
				switch (_gameState)
				{
				case GameState::StageCleared:
					msg = L"STAGE CLEAR";
					msg2 = L"R で次のステージへ";
					break;
				case GameState::RunCleared:
					msg = L"ALL CLEAR";
					msg2 = L"R で最初から";
					break;
				case GameState::GameOver:
					msg = L"GAME OVER";
					msg2 = L"R で最初から";
					break;
				default:
					break;
				}
				if (msg)
				{
					_ui->DrawStringCentered(FontSmall, _dx12->WindowWidth() * 0.5f,
						_dx12->WindowHeight() * 0.4f, msg, { 1, 1, 1, 1 });
					if (_resultTime > 0.8f)
						_ui->DrawStringCentered(FontSmall, _dx12->WindowWidth() * 0.5f,
							_dx12->WindowHeight() * 0.4f + 40 * s,
							msg2, { 1, 1, 1, 0.8f });
				}
			}

			// -- 中央：報酬の 3 択 --
			if (_gameState == GameState::Reward)
			{
				// ★ 全面を暗くする。「ゲームが止まっている」ことが絵で分かる
				//   文字に縁を付けるだけでも読めるが、止まっているかどうかは伝わらない
				_ui->FillRect(0, 0, (float)_dx12->WindowWidth(), (float)_dx12->WindowHeight(),
					{ 0.0f, 0.0f, 0.0f, 0.55f });

				const float cx = _dx12->WindowWidth() * 0.5f;
				const float top = _dx12->WindowHeight() * 0.32f;

				_ui->DrawStringCentered(FontSmall, cx, top, L"報酬を選ぶ", { 1, 1, 1, 1 });

				for (int cat = 0; cat < RewardCategoryCount; ++cat)
				{
					swprintf_s(buf, L"%d  %ls  （%ls）",
						cat + 1, Reward::Name(_offer[cat]), Reward::Detail(_offer[cat]));
					_ui->DrawStringCentered(FontSmall, cx, top + (48 + cat * 40) * s,
						buf, { 1, 1, 1, 1 });
				}
			}
		}

		// -- タイトル --
		if (_gameState == GameState::Title)
		{
			const float w = (float)_dx12->WindowWidth();
			const float h = (float)_dx12->WindowHeight();

			if (_titleImageSlot != 0)
				_ui->PushQuad(0, 0, w, h, { 0, 0 }, { 1, 1 }, { 1, 1, 1, 1 }, _titleImageSlot);

			// ★ 文字を読ませるための暗転。画像の上から薄くかける（0.62 → 0.35 くらいに下げる）
			_ui->FillRect(0, 0, w, h, { 0.0f, 0.0f, 0.0f, 0.35f });

			_ui->FillRect(0, 0, (float)_dx12->WindowWidth(), (float)_dx12->WindowHeight(),
				{ 0.0f, 0.0f, 0.0f, 0.62f });

			const float cx = _dx12->WindowWidth() * 0.5f;
			_ui->DrawStringCentered(FontLarge, cx, h * 0.16f, kTitle, { 1, 1, 1, 1 }, { 0, 0, 0, 1 });

			// ★ 2 列。キーの列は右端を揃えたいところだが、左揃えで十分読める
			const float keyX = _dx12->WindowWidth() * 0.26f;
			const float textX = _dx12->WindowWidth() * 0.44f;
			const float step = _ui->LineHeight(FontSmall) * 1.6f;
			float y = _dx12->WindowHeight() * 0.38f;

			for (const auto& h : kHelp)
			{
				_ui->DrawStringOutlined(FontSmall, keyX, y, h.key,
					{ 0.75f, 0.88f, 1.0f, 1.0f }, { 0, 0, 0, 0.9f }, 2.0f);
				_ui->DrawStringOutlined(FontSmall, textX, y, h.text,
					{ 1, 1, 1, 1 }, { 0, 0, 0, 0.9f }, 2.0f);
				y += step;
			}

			// ★ 点滅させる。_resultTime は else の枝で毎フレーム増えているので、タイマーを作らなくていい
			const float a = 0.45f + 0.45f * sinf(_resultTime * 3.0f);
			_ui->DrawStringCentered(FontSmall, cx, h * 0.80f, kPrompt, { 1, 1, 1, a }, { 0, 0, 0, a });
		}
		_ui->Draw();

		_debugUI->Draw();
		_dx12->EndDraw();
		_dx12->Flip();

		// ★ 表示モードの変更は描画が終わってから
		if (_pendingMode)
		{
			ApplyDisplayMode(*_pendingMode);
			_pendingMode.reset();
		}
	}
}

void Application::Terminate()
{
	_dx12->WaitForGpuIdle();
	// COM / D3D12 オブジェクトの解放を main() の中で終わらせておく
	// (宣言順の逆に破棄されるが、依存関係が分かるように明示的に並べる)
	_playerActor.reset();
	_allyPool.reset();
	_enemyPool.reset();
	_summoner.reset();
	_modelGirl.reset();   // アクターが参照し終わってから解放
	_modelAnt.reset();
	_debugUI.reset();
	_ui.reset();
	_fontSmall.reset();
	_fontLarge.reset();
	_gltfRenderer.reset();
	_ground.reset();
	_groundCircle.reset();
	_pera.reset();
	_dx12.reset();

	// 使用しないクラスの登録解除
	UnregisterClass(_windowClass.lpszClassName, _windowClass.hInstance);

	CoUninitialize();
}

void Application::BuildDebugUI()
{
	ImGui::Begin("Debug");
	ImGui::Text("%.1f fps (%.2f ms)", 1.0f / _timer.RawDeltaTime(), _timer.RawDeltaTime() * 1000);
	ImGui::SliderFloat("distance", &_cameraDistance, 20.0f, 250.0f, "%.1f");
	ImGui::SliderFloat("pitch (deg)", &_cameraPitchDeg, 20.0f, 89.0f, "%.1f");
	ImGui::SliderFloat("fov (deg)", &_cameraFovDeg, 3.0f, 90.0f, "%.1f");
	ImGui::DragFloat3("camera target", &_cameraTarget.x, 0.1f);
	ImGui::Text("eye %.1f, %.1f, %.1f", _cameraEye.x, _cameraEye.y, _cameraEye.z);
	if (ImGui::Button("1920x1080")) RequestDisplayMode(DisplayMode::Windowed1080);
	if (ImGui::Button("1280x720"))  RequestDisplayMode(DisplayMode::Windowed720);

	ImGui::Separator();
	ImGui::InputScalar("seed", ImGuiDataType_U32, &_baseSeed);
	if (ImGui::Button("restart stage")) BeginStage(_stageIndex);
	ImGui::SameLine();
	if (ImGui::Button("next stage"))    BeginStage((_stageIndex + 1) % GameConfig::Run::StageCount);
	ImGui::SameLine();
	if (ImGui::Button("restart run"))   BeginRun();
	ImGui::Text("stage %d / %d", (int)_stageIndex + 1, (int)GameConfig::Run::StageCount);

	if (ImGui::Button("draw rewards")) 
	{
		_offer = Reward::DrawOffer(_rewardRng);
		_gameState = GameState::Reward;
	};
	for (int cat = 0; cat < RewardCategoryCount; ++cat)
	{
		ImGui::Text("%d: %s (%s)", cat + 1,
			ToUtf8(Reward::Name(_offer[cat])).c_str(),
			ToUtf8(Reward::Detail(_offer[cat])).c_str());
		ImGui::SameLine();
		ImGui::PushID(cat);
		if (ImGui::Button("apply")) ApplyReward(_offer[cat]);
		ImGui::PopID();
	}

	ImGui::Separator();

	const POINT m = _input.MousePos();
	ImGui::Text("cursor %ld, %ld", m.x, m.y);
	if (_cursorOnGround) ImGui::Text("ground %.2f, %.2f", _cursorGround.x, _cursorGround.z);
	else ImGui::Text("ground none");

	ImGui::Separator();

	const auto& pp = _playerActor->Position();
	ImGui::Text("player %.2f, %.2f", pp.x, pp.z);
	auto& pt = _playerLogic->Tuning();
	ImGui::SliderFloat("attack range", &pt.attackRange, 0.1f, 3.0f, "%.1f m");
	ImGui::SliderFloat("attack cooldown", &pt.attackCooldown, 0.1f, 5.0f, "%.1f m");
	ImGui::SliderFloat("walk speed", &pt.walkSpeed, 1.0f, 10.0f, "%.1f");


	ImGui::Separator();

	auto& t = _allyPool->Tuning();
	ImGui::SliderInt("ally max hp", &t.maxHp, 1, 10);
	ImGui::SliderFloat("attack interval", &t.attackInterval, 0.1f, 10.0f, "%.1f m");
	ImGui::SliderFloat("detect range", &t.detectRange, 1.0f, 12.0f, "%.1f m");
	ImGui::SliderFloat("leash range", &t.leashRange, 1.0f, 16.0f, "%.1f m");
	ImGui::SliderFloat("ally speed", &t.moveSpeed, 1.0f, 8.0f, "%.1f");
	// ★ leash < detect にすると、境界の味方が毎フレーム Hold ↔ Seek を往復して足が震える
	if (t.leashRange < t.detectRange * 1.3f) t.leashRange = t.detectRange * 1.3f;

	ImGui::Checkbox("show ranges", &_showRanges);

	if (_showRanges)
		for (size_t i = 0; i < _allyPool->Size(); ++i)
			if (_allyPool->IsActive(i))
				_groundCircle->Add(_allyPool->At(i)->Home(), t.detectRange,
					{ 0.2f, 0.8f, 0.3f, 0.25f }, 0.04f);

	int limit = (int)_allyPool->ActiveLimit();
	if (ImGui::SliderInt("summon limit", &limit, 1, (int)GameConfig::Summon::Capacity))
		_allyPool->SetActiveLimit((size_t)limit);

	ImGui::SliderInt("max stock", &_summoner->Tuning().maxStock, 4, 40);

	ImGui::Separator();

	ImGui::SliderFloat("summon range", &_summoner->Tuning().maxRange, 2.0f, 25.0f, "%.1f m");
	ImGui::SliderFloat("cooldown", &_summoner->Tuning().cooldown, 0.0f, 10.0f, "%.2f s");
	ImGui::Text("allies %d / %d", (int)_allyPool->ActiveCount(), (int)_allyPool->ActiveLimit());


	ImGui::Separator();
	ImGui::SliderFloat("selection radius", &_selection->RadiusRef(), 0.5f, 8.0f, "%.1f m");
	ImGui::Text("picked %d", (int)_selection->PickedCount());

	ImGui::Separator();
	ImGui::Combo("spawn kind", &_debugSpawnKind, "Brute\0Spitter\0Boss\0");
	ImGui::Text("enemies %d / %d (E = spawn at cursor)",
		(int)_enemyPool->ActiveCount(), (int)_enemyPool->ActiveLimit());
	if (ImGui::Button("clear enemies")) _enemyPool->ResetAll();

	auto& et = _enemyPool->Tuning(static_cast<EnemyKind>(_debugSpawnKind));
	ImGui::SliderFloat("chase speed", &et.chaseSpeed, 0.5f, 6.0f, "%.1f");
	ImGui::SliderFloat("telegraph", &et.main.telegraphTime, 0.2f, 3.0f, "%.2f s");
	ImGui::SliderFloat("area radius", &et.main.radius, 1.0f, 8.0f, "%.1f m");
	ImGui::SliderFloat("area range", &et.areaRange, 1.0f, 8.0f, "%.1f m");
	ImGui::SliderFloat("area cooldown", &et.areaCooldown, 0.1f, 5.0f, "%.1f m");
	ImGui::SliderFloat("attack lead", &et.main.leadTime, 0.0f, 1.5f);

	for (size_t i = 0; i < _enemyPool->Size(); ++i)
	{
		if (!_enemyPool->IsActive(i)) continue;
		Enemy* e = _enemyPool->At(i);
		ImGui::Text("enemy[%d] %-10s hp %d  att %d  irr %.1f/%.1f", (int)i,
			e->StateName(), e->HP(), e->AttachedCount(), e->Irritation(), e->ShakeLimit());

		auto& et = _enemyPool->Tuning(static_cast<EnemyKind>(_debugSpawnKind));
		ImGui::SliderFloat("shake min", &et.shakeLimitMin, 0.5f, 8.0f, "%.1f");
		ImGui::SliderFloat("shake max", &et.shakeLimitMax, 0.5f, 8.0f, "%.1f");
		if (et.shakeLimitMax < et.shakeLimitMin) et.shakeLimitMax = et.shakeLimitMin;
	}
	// 画面の 4 隅を地面に落とすと、固定カメラで見えている範囲がそのまま出る
	// ここの数字が 02-仕様.md の「ステージの寸法」になる
	ShowVisibleGroundArea();
	ImGui::End();
}

void Application::ShowVisibleGroundArea()
{
	const int w = _dx12->WindowWidth();
	const int h = _dx12->WindowHeight();
	const auto& vp = _dx12->ViewProj();

	// 画面の 4 隅。クライアント座標なので左上が (0, 0)
	DirectX::XMFLOAT3 tl{}, tr{}, bl{}, br{};
	const bool okTop =
		ScreenToGroundPlane(0.0f, 0.0f, w, h, vp, 0.0f, tl) &&
		ScreenToGroundPlane(float(w), 0.0f, w, h, vp, 0.0f, tr);
	const bool okBottom =
		ScreenToGroundPlane(0.0f, float(h), w, h, vp, 0.0f, bl) &&
		ScreenToGroundPlane(float(w), float(h), w, h, vp, 0.0f, br);

	if (!okTop)
	{
		// 画面の上端が地平線より上を向いている。画角を狭めるか、カメラを下げる
		ImGui::TextColored(ImVec4(1.0f, 0.4f, 0.4f, 1.0f), "horizon visible");
		return;
	}
	if (!okBottom) return;

	// 奥のほうが広い台形になる。実際に遊べるのは内接する矩形なので、
	// 幅は手前（狭いほう）を、奥行きは手前の z から奥の z までを採る
	const float nearWidth = br.x - bl.x;
	const float farWidth = tr.x - tl.x;
	const float depth = tl.z - bl.z;

	// 注視点に置いたものが画面で何 px になるか。1.6m のキャラなら 1.6 倍すればよい
	const float pxPerMeter = h /
		(2.0f * _cameraDistance * tanf(DirectX::XMConvertToRadians(_cameraFovDeg) * 0.5f));

	ImGui::Text("z %.1f .. %.1f", bl.z, tl.z);
	ImGui::Text("width %.1f / %.1f (%.2fx)", nearWidth, farWidth, farWidth / nearWidth);
	ImGui::Text("stage %.1f x %.1f", nearWidth, depth);
	ImGui::Text("scale %.0f px/m", pxPerMeter);
}

// 2 体の重なりを、押しの強さの比で分け合って解消する
static void PushApart(CharacterController& a, CharacterController& b)
{
	float pushX = 0.0f, pushZ = 0.0f;
	if (!ResolveXZ(a.BodySphere(), b.BodySphere(), pushX, pushZ)) return;

	const float total = a.PushWeight() + b.PushWeight();
	if (total <= 0.0f) return;

	a.PushXZ(pushX * (b.PushWeight() / total), pushZ * (b.PushWeight() / total));
	b.PushXZ(-pushX * (a.PushWeight() / total), -pushZ * (a.PushWeight() / total));
}

void Application::ResolveAttacks()
{
	// ⓪ プレイヤーの自動攻撃 → 敵
	if (_playerLogic->IsAttackActive())
	{
		const Sphere atk = _playerLogic->AttackSphere();
		for (size_t i = 0; i < _enemyPool->Size(); ++i)
		{
			if (!_enemyPool->IsActive(i)) continue;
			Enemy* e = _enemyPool->At(i);
			if (e->IsDead()) continue;
			if (!Intersects(atk, e->BodySphere())) continue;
			const auto& p = _playerActor->Position();
			e->TakeDamage(GameConfig::Player::AttackDamage,
				_playerLogic->AttackId(), p.x, p.z);
		}
	}
	// ① 敵の範囲攻撃 → プレイヤーと味方
	for (size_t i = 0; i < _enemyPool->Size(); ++i)
	{
		if (!_enemyPool->IsActive(i)) continue;
		Enemy* e = _enemyPool->At(i);
		if (!e->IsAreaActive()) continue;

		const Sphere area = e->AreaSphere();

		if (Intersects(area, _playerController->BodySphere()))
			_playerLogic->TakeDamage(1);

		for (size_t a = 0; a < _allyPool->Size(); ++a)
		{
			if (!_allyPool->IsActive(a)) continue;
			Ally* ally = _allyPool->At(a);
			// ★ Attach 中も巻き込む。取り付いた味方が自爆に巻かれるのが企画の核
			if (Intersects(area, ally->BodySphere()))
				ally->TakeDamage(1, e->AttackId());
		}
	}

	// ★ 敵ごとに取り付かれている数を数える。Enemy 自身は味方を見ないので外から渡す
	_attached.assign(_enemyPool->Size(), 0);
	for (size_t a = 0; a < _allyPool->Size(); ++a)
	{
		if (!_allyPool->IsActive(a)) continue;
		const Ally* ally = _allyPool->At(a);
		if (!ally->IsAttached()) continue;
		const int ti = ally->TargetIndex();
		if (ti >= 0 && (size_t)ti < _attached.size()) ++_attached[ti];
	}
	for (size_t i = 0; i < _enemyPool->Size(); ++i)
		_enemyPool->At(i)->SetAttachedCount(_attached[i]);

	// ② 味方の取り付き → 敵（継続ダメージ）
	for (size_t a = 0; a < _allyPool->Size(); ++a)
	{
		if (!_allyPool->IsActive(a)) continue;
		Ally* ally = _allyPool->At(a);
		if (!ally->ConsumeAttachHit()) continue;

		const int ti = ally->TargetIndex();
		if (ti < 0) continue;
		_enemyPool->At(ti)->TakeAttachDamage(1, ally->AttackId());
	}
}

void Application::ResolveCollisions()
{
	constexpr int Iterations = 3;
	for (int iter = 0; iter < Iterations; ++iter)
	{
		_collisionGrid.Build(_allControllers);

		// マスに入った小さいもの同士
		for (size_t i = 0; i < _allControllers.size(); ++i)
		{
			auto& a = *_allControllers[i];
			if (!a.IsCollisionEnabled()) continue;
			if (!CollisionGrid::IsSmall(a.Radius())) continue; 

			_collisionGrid.GatherCandidates(i, a.Position(), _candidates);
			for (int j : _candidates) PushApart(a, *_allControllers[j]);
		}

		// マスに入らなかった大きいものは、全員と総当たり
		for (int li : _collisionGrid.LargeIndices())
		{
			auto& a = *_allControllers[li];
			for (size_t j = 0; j < _allControllers.size(); ++j)
			{
				if (static_cast<int>(j) == li) continue;

				auto& b = *_allControllers[j];
				if (!b.IsCollisionEnabled()) continue;

				// 大きいもの同士は 2 回処理されてしまうので、片側だけに絞る
				if (!CollisionGrid::IsSmall(b.Radius()) && static_cast<int>(j) < li) continue;

				PushApart(a, b);
			}
		}
	}
}

void Application::ClampToStage(CharacterController& c) const
{
	// Phase 1 は障害物が無いので、矩形に丸めるだけで足りる
	// 体の中心を丸めるので、半径のぶん内側に寄せないと体が半分はみ出す
	const float r = c.Radius();
	const auto& p = c.Position();

	const float x = std::clamp(p.x,
		-GameConfig::Stage::HalfWidth + r, GameConfig::Stage::HalfWidth - r);
	const float z = std::clamp(p.z,
		-GameConfig::Stage::HalfDepth + r, GameConfig::Stage::HalfDepth - r);

	// 位置の実体は GltfActor が持っているので、押し戻しの形で動かす
	c.PushXZ(x - p.x, z - p.z);
}

size_t Application::RemainingEnemies() const
{
	size_t n = 0;
	for (size_t i = 0; i < _enemyPool->Size(); ++i)
		if (_enemyPool->IsActive(i) && !_enemyPool->At(i)->IsDead()) ++n;
	return n;
}

void Application::BeginStage(size_t index)
{
	const int survivors = (index == 0) ? 0 : static_cast<int>(_allyPool->AliveCount());

	_stageIndex = index;
	_allyPool->ResetAll();
	_enemyPool->ResetAll();

	if (index == 0) _summoner->Reset();
	else            _summoner->CarryOver(survivors);

	_selection->Reset();
	_playerLogic->Reset({ 0.0f, 0.0f, -8.0f });
	SpawnStageEnemies(GameConfig::Run::Stages[index]);
	_gameState = GameState::Playing;
	_resultTime = 0.0f;
}

void Application::BeginRun()
{
	_rewardRng.seed(_baseSeed);
	_enemyPool->SetBaseSeed(_baseSeed);
	_enemyPool->ResetTunings();
	// ★★ ここだけが _tuning を GameConfig に戻す場所。
	//   BeginStage でやると次のステージで報酬が消え、
	//   ここでやり忘れるとランを始め直しても報酬が残る
	_allyPool->Tuning() = AllyTuning{};
	_summoner->Tuning() = SummonerTuning{};
	_playerLogic->Tuning() = PlayerTuning{};
	_allyPool->SetActiveLimit(GameConfig::Summon::InitialLimit);
	BeginStage(0);
}

void Application::SpawnStageEnemies(const GameConfig::Run::StageComposition& comp)
{
	// ★ 固定配置。7-b は数値を測る作業なので、毎回違う配置だと比べられない
	//   乱数を入れるのは報酬抽選が入る Phase 2 から（02-仕様.md ⑤）
	static constexpr DirectX::XMFLOAT3 kBrutePos[] = {
		{ -14.0f, 0.0f,  10.0f },
		{ -6.0f, 0.0f,  13.0f },
		{ 6.0f, 0.0f,  13.0f },{ 14.0f, 0.0f,  10.0f },
		{ -16.0f, 0.0f,   2.0f },{ 16.0f, 0.0f,   2.0f },
		{ -8.0f, 0.0f,   6.0f },{ 8.0f, 0.0f,   6.0f },
		{ 6.0f, 0.0f,  18.0f },{ 14.0f, 0.0f,  15.0f },
		{ -16.0f, 0.0f,   7.0f },{ 16.0f, 0.0f,   7.0f },
		{ -8.0f, 0.0f,   11.0f },{ 8.0f, 0.0f,   11.0f },
	};
	static_assert(std::size(kBrutePos) >= GameConfig::Run::MaxBrute(), "Brute の配置が足りない");

	static constexpr DirectX::XMFLOAT3 kSpitterPos[] = {
		{ 18.0f, 0.0f,  18.0f },
		{ -18.0f, 0.0f,   10.0f },{ 18.0f, 0.0f,   10.0f },
		{ -16.0f, 0.0f,   15.0f },{ 16.0f, 0.0f,   15.0f },
	};
	static_assert(std::size(kSpitterPos) >= GameConfig::Run::MaxSpitter(), "Spitter の配置が足りない");

	static constexpr DirectX::XMFLOAT3 kBossPos[] = { { 0.0f, 0.0f, 16.0f } };   // 奥の中央
	static_assert(std::size(kBossPos) >= GameConfig::Run::MaxBoss(), "Boss の配置が足りない");

	for (size_t i = 0; i < comp.brute; ++i) _enemyPool->Spawn(kBrutePos[i], EnemyKind::Brute);
	for (size_t i = 0; i < comp.spitter; ++i) _enemyPool->Spawn(kSpitterPos[i], EnemyKind::Spitter);
	for (size_t i = 0; i < comp.boss; ++i) _enemyPool->Spawn(kBossPos[i], EnemyKind::Boss);
}

void Application::ApplyReward(size_t index)
{
	const RewardContext ctx{
		_allyPool->Tuning(), _summoner->Tuning(), _playerLogic->Tuning(), *_allyPool , *_summoner};
	Reward::Apply(index, ctx);
}