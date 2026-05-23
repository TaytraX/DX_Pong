#include "context.h"

void createCommandQueue();
void createSwapChain(HWND hwnd);
void createBufferClear(HWND hwnd);
void loadAssets();

Context context;
Instance objects[3] = {
    Instance{ DirectX::XMFLOAT2( 0.0f, 0.0f), DirectX::XMFLOAT2(0.06f, 0.1f), DirectX::XMFLOAT4(1.0f, 0.0f, 0.0f, 1.0f) },      // ball
	Instance{ DirectX::XMFLOAT2( 0.9f, 0.0f), DirectX::XMFLOAT2(0.08f, 1.0f), DirectX::XMFLOAT4(0.0f, 1.0f, 0.7f, 1.0f) },      // right paddle (player1)
	Instance{ DirectX::XMFLOAT2(-0.9f, 0.0f), DirectX::XMFLOAT2(0.08f, 1.0f), DirectX::XMFLOAT4(0.0f, 1.0f, 0.7f, 1.0f) },      // left paddle  (player2)
};

InstanceRaw raw[_countof(objects)];

InstanceRaw Instance::toRaw() const {
	InstanceRaw raw;
    DirectX::XMMATRIX transform = DirectX::XMMatrixScaling(scale.x, scale.y, 1.0f)
        * DirectX::XMMatrixTranslation(position.x, position.y, 0.0f);
    for (int i = 0; i < 4; i++) {
		raw.transform[i] = DirectX::XMFLOAT4(transform.r[i].m128_f32[0], transform.r[i].m128_f32[1], transform.r[i].m128_f32[2], transform.r[i].m128_f32[3]);
    }
	raw.color = color;
	return raw;
}

void PopulateCommandList() {
    // Command list allocators can only be reset when the associated 
    // command lists have finished execution on the GPU; apps should use 
    // fences to determine GPU execution progress.
    context.m_commandAllocator->Reset();

    // However, when ExecuteCommandList() is called on a particular command 
    // list, that command list can then be reset at any time and must be before 
    // re-recording.
    context.commandList->Reset(context.m_commandAllocator.Get(), context.pipelineState.Get());

    // Set necessary state.
    context.commandList->SetGraphicsRootSignature(context.rootSignature.Get());
    context.commandList->RSSetViewports(1, &context.viewport);
    context.commandList->RSSetScissorRects(1, &context.scissorRect);

    // Indicate that the back buffer will be used as a render target.
    auto barrier = CD3DX12_RESOURCE_BARRIER::Transition(context.renderTargets[context.frameIndex].Get(), D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET);
    context.commandList->ResourceBarrier(1, &barrier);

    CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(context.m_rtvHeap->GetCPUDescriptorHandleForHeapStart(), context.frameIndex, context.m_rtvDescriptorSize);
    context.commandList->OMSetRenderTargets(1, &rtvHandle, FALSE, nullptr);

    // Record commands.
    const float clearColor[] = { 0.0f, 0.2f, 0.4f, 1.0f };
    context.commandList->ClearRenderTargetView(rtvHandle, clearColor, 0, nullptr);
    context.commandList->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    context.commandList->IASetVertexBuffers(0, 1, &context.instanceBufferView);
    context.commandList->DrawInstanced(6, _countof(objects), 0, 0);

    // Indicate that the back buffer will now be used to present.
    barrier = CD3DX12_RESOURCE_BARRIER::Transition(context.renderTargets[context.frameIndex].Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, D3D12_RESOURCE_STATE_PRESENT);
    context.commandList->ResourceBarrier(1, &barrier);

    context.commandList->Close();
}

void WaitForPreviousFrame() {
    // WAITING FOR THE FRAME TO COMPLETE BEFORE CONTINUING IS NOT BEST PRACTICE.
    // This is code implemented as such for simplicity. More advanced samples 
    // illustrate how to use fences for efficient resource usage.

    // Signal and increment the fence value.
    const UINT64 fence = context.fenceValue;
    context.commandQueue->Signal(context.fence.Get(), fence);
    context.fenceValue++;

    // Wait until the previous frame is finished.
    if (context.fence->GetCompletedValue() < fence)
    {
        context.fence->SetEventOnCompletion(fence, context.fenceEvent);
        WaitForSingleObject(context.fenceEvent, INFINITE);
    }

    context.frameIndex = context.swapChain->GetCurrentBackBufferIndex();
}

void initRenderer(HWND hwnd) {
    CreateDXGIFactory1(IID_PPV_ARGS(&context.factory));
    D3D12CreateDevice(context.adapter.Get(), D3D_FEATURE_LEVEL_12_0, IID_PPV_ARGS(&context.device));
    createCommandQueue();
    createSwapChain(hwnd);
    createBufferClear(hwnd);
    loadAssets();
}

void createCommandQueue() {
    D3D12_COMMAND_QUEUE_DESC queueDesc = {};
    queueDesc.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
    queueDesc.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;

    context.device->CreateCommandQueue(&queueDesc, IID_PPV_ARGS(&context.commandQueue));
}

void createSwapChain(HWND hwnd) {
    RECT rect;
    GetClientRect(hwnd, &rect);
    context.viewport = { 0.0f, 0.0f, (float)(rect.right - rect.left), (float)(rect.bottom - rect.top), 0.0f, 1.0f };
    context.scissorRect = { 0, 0, rect.right - rect.left, rect.bottom - rect.top };

    DXGI_SWAP_CHAIN_DESC swapChainDesc = {};
    swapChainDesc.BufferCount = FrameCount;
    swapChainDesc.BufferDesc.Width = rect.right - rect.left;
    swapChainDesc.BufferDesc.Height = rect.bottom - rect.top;
    swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDesc.OutputWindow = hwnd;
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.Windowed = TRUE;

    ComPtr<IDXGISwapChain> swapChain1;
    context.factory.Get()->CreateSwapChain(
        context.commandQueue.Get(),
        &swapChainDesc,
        &swapChain1
    );

    swapChain1.As(&context.swapChain);
    context.factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
}

void createBufferClear(HWND hwnd) {
    context.factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);

    context.frameIndex = context.swapChain->GetCurrentBackBufferIndex();

    // Create descriptor heaps.
    {
        // Describe and create a render target view (RTV) descriptor heap.
        D3D12_DESCRIPTOR_HEAP_DESC rtvHeapDesc = {};
        rtvHeapDesc.NumDescriptors = FrameCount;
        rtvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
        rtvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
        context.device->CreateDescriptorHeap(&rtvHeapDesc, IID_PPV_ARGS(&context.m_rtvHeap));

        context.m_rtvDescriptorSize = context.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    }

    // Create frame resources.
    {
        CD3DX12_CPU_DESCRIPTOR_HANDLE rtvHandle(context.m_rtvHeap->GetCPUDescriptorHandleForHeapStart());

        // Create a RTV for each frame.
        for (UINT n = 0; n < FrameCount; n++)
        {
            context.swapChain->GetBuffer(n, IID_PPV_ARGS(&context.renderTargets[n]));
            context.device->CreateRenderTargetView(context.renderTargets[n].Get(), nullptr, rtvHandle);
            rtvHandle.Offset(1, context.m_rtvDescriptorSize);
        }
    }

    context.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&context.m_commandAllocator));
}

void loadAssets() {
	HRESULT hr;
    // Create an empty root signature.
    {
        CD3DX12_ROOT_SIGNATURE_DESC rootSignatureDesc;
        rootSignatureDesc.Init(0, nullptr, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT);

        ComPtr<ID3DBlob> signature;
        ComPtr<ID3DBlob> error;
        D3D12SerializeRootSignature(&rootSignatureDesc, D3D_ROOT_SIGNATURE_VERSION_1, &signature, &error);
        hr = context.device->CreateRootSignature(0, signature->GetBufferPointer(), signature->GetBufferSize(), IID_PPV_ARGS(&context.rootSignature));
        if (FAILED(hr)) {
			throw ("Failed to create root signature");
        }
    }

    // Create the pipeline state, which includes compiling and loading shaders.
    {
        ID3DBlob* vertexShader;
        ID3DBlob* pixelShader;

#if defined(_DEBUG)
        // Enable better shader debugging with the graphics debugging tools.
        UINT compileFlags = D3DCOMPILE_DEBUG | D3DCOMPILE_SKIP_OPTIMIZATION;
#else
        UINT compileFlags = 0;
#endif
        D3DCompileFromFile(L"PShader.hlsl", nullptr, nullptr, "PSMain", "ps_5_0", compileFlags, 0, &pixelShader, nullptr);
        D3DCompileFromFile(L"VShader.hlsl", nullptr, nullptr, "VSMain", "vs_5_0", compileFlags, 0, &vertexShader, nullptr);

        // Define the vertex input layout.
        D3D12_INPUT_ELEMENT_DESC inputElementDescs[] =
        {
            { "TRANSFORM_MATRIX", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0,  0, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
            { "TRANSFORM_MATRIX", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
            { "TRANSFORM_MATRIX", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 32, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
            { "TRANSFORM_MATRIX", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 48, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
            { "COLOR",            0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 64, D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 }
        };

        // Describe and create the graphics pipeline state object (PSO).
        D3D12_GRAPHICS_PIPELINE_STATE_DESC psoDesc = {};
        psoDesc.InputLayout = { inputElementDescs, _countof(inputElementDescs) };
        psoDesc.pRootSignature = context.rootSignature.Get();
        psoDesc.VS = { reinterpret_cast<UINT8*>(vertexShader->GetBufferPointer()), vertexShader->GetBufferSize() };
        psoDesc.PS = { reinterpret_cast<UINT8*>(pixelShader->GetBufferPointer()), pixelShader->GetBufferSize() };
        psoDesc.RasterizerState = CD3DX12_RASTERIZER_DESC(D3D12_DEFAULT);
        psoDesc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        psoDesc.BlendState = CD3DX12_BLEND_DESC(D3D12_DEFAULT);
        psoDesc.DepthStencilState.DepthEnable = FALSE;
        psoDesc.DepthStencilState.StencilEnable = FALSE;
        psoDesc.SampleMask = UINT_MAX;
        psoDesc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
        psoDesc.NumRenderTargets = 1;
        psoDesc.RTVFormats[0] = DXGI_FORMAT_R8G8B8A8_UNORM;
        psoDesc.SampleDesc.Count = 1;
        hr = context.device->CreateGraphicsPipelineState(&psoDesc, IID_PPV_ARGS(&context.pipelineState));
        if (FAILED(hr)) {
            throw ("Failed to create graphics pipeline state");
        }
    }

    // Create the vertex buffer.
    {
        InstanceRaw raw[_countof(objects)];
		for (int i = 0; i < _countof(objects); i++) {
			raw[i] = objects[i].toRaw();
		}
        const UINT instanceBufferSize = sizeof(raw);

        // Note: using upload heaps to transfer static data like vert buffers is not 
        // recommended. Every time the GPU needs it, the upload heap will be marshalled 
        // over. Please read up on Default Heap usage. An upload heap is used here for 
        // code simplicity and because there are very few verts to actually transfer.
        CD3DX12_HEAP_PROPERTIES heapProps(D3D12_HEAP_TYPE_UPLOAD);
        auto desc = CD3DX12_RESOURCE_DESC::Buffer(instanceBufferSize);
        hr = context.device->CreateCommittedResource(
            &heapProps,
            D3D12_HEAP_FLAG_NONE,
            &desc,
            D3D12_RESOURCE_STATE_GENERIC_READ,
            nullptr,
            IID_PPV_ARGS(&context.instanceBuffer));

		if (FAILED(hr)) {
			throw ("Failed to create vertex buffer");
		}

        // Copy the triangle data to the vertex buffer.
        UINT8* pVertexDataBegin;
        CD3DX12_RANGE readRange(0, 0);        // We do not intend to read from this resource on the CPU.
        hr = context.instanceBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pVertexDataBegin));
        if (FAILED(hr)) {
            throw ("Failed to map instance buffer");
        }
        memcpy(pVertexDataBegin, raw, sizeof(raw));
        context.instanceBuffer->Unmap(0, nullptr);

        // Initialize the vertex buffer view.
        context.instanceBufferView.BufferLocation = context.instanceBuffer->GetGPUVirtualAddress();
        context.instanceBufferView.StrideInBytes = sizeof(InstanceRaw);
        context.instanceBufferView.SizeInBytes = instanceBufferSize;
    }

    // Create the command list.
    context.device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, context.m_commandAllocator.Get(), context.pipelineState.Get(), IID_PPV_ARGS(&context.commandList));

    // Command lists are created in the recording state, but there is nothing
    // to record yet. The main loop expects it to be closed, so close it now.
    context.commandList->Close();

    // Create synchronization objects and wait until assets have been uploaded to the GPU.
    {
        hr = context.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&context.fence));
        if (FAILED(hr)) {
            throw ("Failed to create fence");
        }
        context.fenceValue = 1;

        // Create an event handle to use for frame synchronization.
        context.fenceEvent = CreateEvent(nullptr, FALSE, FALSE, nullptr);
        if (context.fenceEvent == nullptr)
        {
            throw(HRESULT_FROM_WIN32(GetLastError()));
        }

        // Wait for the command list to execute; we are reusing the same command 
        // list in our main loop but for now, we just want to wait for setup to 
        // complete before continuing.
        WaitForPreviousFrame();
    }
}

void OnRender() {
    // Record all the commands we need to render the scene into the command list.
    PopulateCommandList();

    // Execute the command list.
    ID3D12CommandList* ppCommandLists[] = { context.commandList.Get() };
    context.commandQueue->ExecuteCommandLists(_countof(ppCommandLists), ppCommandLists);

    // Present the frame.
    context.swapChain->Present(1, 0);

    WaitForPreviousFrame();
}

void OnUpdate() {
    for (int i = 0; i < _countof(objects); i++) {
        raw[i] = objects[i].toRaw();
    }
    UINT8* pVertexDataBegin;
    CD3DX12_RANGE readRange(0, 0);        // We do not intend to read from this resource on the CPU.
    context.instanceBuffer->Map(0, &readRange, reinterpret_cast<void**>(&pVertexDataBegin));
    
    memcpy(pVertexDataBegin, raw, sizeof(raw));
    context.instanceBuffer->Unmap(0, nullptr);
}

void OnDestroy() {
    // Wait for the GPU to be done with all resources.
    WaitForPreviousFrame();

    CloseHandle(context.fenceEvent);
}