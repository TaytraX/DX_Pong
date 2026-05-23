#pragma once

#include <d3d12.h>
#include <directxmath.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h>
#include "d3dx12.h"
#include <Windows.h>
#include <wrl.h>

#pragma comment(lib, "d3dcompiler.lib")

static const UINT FrameCount = 2;

using namespace Microsoft::WRL;

struct InstanceRaw {
	DirectX::XMFLOAT4 transform[4];
	DirectX::XMFLOAT4   color;
};

struct Instance {
	DirectX::XMFLOAT2 position;
	DirectX::XMFLOAT2 scale;
	DirectX::XMFLOAT4 color;

public:
	InstanceRaw toRaw() const;
};

struct Context {
	D3D12_VIEWPORT viewport;
	D3D12_RECT scissorRect;
	ComPtr<IDXGIFactory4> factory;
	ComPtr<ID3D12Device> device;
	ComPtr<ID3D12Resource> renderTargets[FrameCount];
	ComPtr<ID3D12CommandAllocator> m_commandAllocator;
	ComPtr<ID3D12RootSignature> rootSignature;
	ComPtr<IDXGIAdapter4> adapter;
	ComPtr<ID3D12CommandQueue> commandQueue;
	ComPtr<IDXGISwapChain3> swapChain;
	ComPtr<ID3D12DescriptorHeap> m_rtvHeap;
	ComPtr<ID3D12PipelineState> pipelineState;
	ComPtr<ID3D12GraphicsCommandList> commandList;
	UINT m_rtvDescriptorSize;

	// App resources.
	ComPtr<ID3D12Resource> instanceBuffer;
	D3D12_VERTEX_BUFFER_VIEW instanceBufferView;

	UINT frameIndex;
	HANDLE fenceEvent;
	ComPtr<ID3D12Fence> fence;
	UINT64 fenceValue;
};
extern Context context;
extern Instance objects[3];

void initRenderer(HWND hwnd);
void OnRender();
void OnUpdate();
void OnDestroy();