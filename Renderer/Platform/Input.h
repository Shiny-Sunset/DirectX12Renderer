#pragma once
#include <Windows.h>
#include <array>

// キーボードとマウスの状態を 1 フレーム分まとめて保持するクラス
// 「押している間」と「押した瞬間」を区別できるようにする
class Input
{
public:
    // 毎フレーム、メッセージ処理の後に 1 回だけ呼ぶ
    void Update(HWND hwnd);

    // @param key 仮想キーコード（'W' や VK_SPACE など）
    bool IsPressed(int key) const;     // 押している間ずっと true
    bool IsTriggered(int key) const;   // 押した瞬間のフレームだけ true
    bool IsReleased(int key) const;    // 離した瞬間のフレームだけ true
    bool IsWindowActive() const { return _active; }

    // マウスの移動量（前フレームからの差。カメラの回転に使う）
    float MouseDeltaX() const { return _mouseDeltaX; }
    float MouseDeltaY() const { return _mouseDeltaY; }

    // マウスの位置（クライアント座標。画面のどこを指しているか）
    // 画面外にあるとマイナスやクライアント幅より大きい値になるので、使う側で確かめる
    POINT MousePos() const { return _mouseClient; }

    // このフレームに回ったホイールの量。1 ノッチ = WHEEL_DELTA (120)
    int WheelDelta() const { return _wheelDelta; }

    // ホイールはキーの状態として読めないので、WM_MOUSEWHEEL を受けて渡してもらう
    // ウィンドウプロシージャから呼ぶ
    void OnMouseWheel(int delta) { _wheelAccum += delta; }

private:
    static constexpr size_t KeyCount = 256;

    std::array<BYTE, KeyCount> _current = {};    // 今フレームのキー状態
    std::array<BYTE, KeyCount> _previous = {};   // 前フレームのキー状態

    POINT _prevMousePos = {};
    POINT _mouseClient = {};
    float _mouseDeltaX = 0.0f;
    float _mouseDeltaY = 0.0f;

    // ホイールは 2 つに分ける。足し込む側と、1 フレーム分として読む側
    int _wheelAccum = 0;   // ウィンドウプロシージャが足す（いつ来るか決まっていない）
    int _wheelDelta = 0;   // Update が移してきた、このフレームの値
    bool _hasPrevMouse = false;
    bool _active = false;
};