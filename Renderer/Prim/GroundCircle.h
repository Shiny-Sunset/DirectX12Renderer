#pragma once
#include <d3d12.h>
#include <DirectXMath.h>
#include <wrl.h>
#include <vector>

class Dx12Wrapper;

class GroundCircle
{
public:
    explicit GroundCircle(Dx12Wrapper& dx12);
    ~GroundCircle();

    bool Init();
    
    void Clear() { _circles.clear(); }
    
    // @param center 円の中心（ワールド。y は無視して地面に置く）
    // @param radius 半径（m）
    // @param color  rgb = 色（リニア）, a = 不透明度
    // @param ringWidth 輪の太さ。半径に対する比。1.0 で塗りつぶし
    void Add(const DirectX::XMFLOAT3& center, float radius, const DirectX::XMFLOAT4& color, float ringWidth = 0.18f);

    void Draw();

private:
    template<class T> using ComPtr = Microsoft::WRL::ComPtr<T>;

    struct Vertex
    {
        DirectX::XMFLOAT2 pos;   // -1〜1
    };

    struct Circle
    {
        DirectX::XMFLOAT4 posRadius;   // xyz = 中心, w = 半径
        DirectX::XMFLOAT4 color;       // rgb = 色（リニア）, a = 不透明度
        float ringWidth;               // 輪の太さ（0〜1）
        float _pad[3];
    };

    bool CreateVertexAndIndexBuffer();
    bool CreateInstanceBuffer();
    bool CompileShaders();
    bool CreateRootSignature();   // b0 = シーン, t0 = インスタンス（ルート SRV）
    bool CreatePipelineState();

    Dx12Wrapper& _dx12;

    std::vector<Circle> _circles;
    UINT _stride = 0;
    uint8_t* _mapped = nullptr;

    ComPtr<ID3DBlob> _vsBlob;
    ComPtr<ID3DBlob> _psBlob;

    ComPtr<ID3D12Resource> _vertBuff;
    D3D12_VERTEX_BUFFER_VIEW _vbView = {};
    ComPtr<ID3D12Resource> _idxBuff;
    D3D12_INDEX_BUFFER_VIEW _ibView = {};
    ComPtr<ID3D12Resource> _instanceBuff;
    ComPtr<ID3D12RootSignature> _rootSignature;
    ComPtr<ID3D12PipelineState> _pipelineState;
    static constexpr UINT MaxCircles = 128;
};