//--------------------------------------------------------------------------------------
// File: ShaderTestScene.cpp
//
// シェーダーをテストするシーン
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#include "pch.h"
#include "ShaderTestScene.h"

#include <DirectXTK_Utilities/ReadData.h>
#include <ImGui/ImGuizmo.h>

using namespace DirectX;

// 更新
void ShaderTestScene::Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext)
{
    Imase::DebugRenderer& debugRenderer = gameContext.debugRenderer;

    // デバッグカメラの更新（ImGuizmoの上ならカメラは動かない）
    m_debugCamera->Update(!ImGuizmo::IsOver());

    // 猿のモデルの移動と回転
    m_monkeyPosition.y = 2.0f + sinf(gameContext.timer.GetTotalSeconds()) * 0.5f;
    m_monkeyRotationY += XMConvertToRadians(0.1f);

    debugRenderer.DrawText({ 0.0f, 0.0f }, L"ShaderTestScene");
}

// 描画
void ShaderTestScene::Render(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    // ----- 各行列の設定 ----- //
    SimpleMath::Matrix world, view, proj;

    // ============================================================================== //
    // Pass1 シャドウマップの作成
    // ============================================================================== //
    auto rtv = m_shadowMapRT->GetRenderTargetView();
    auto srv = m_shadowMapRT->GetShaderResourceView();
    auto dsv = m_shadowMapDS->GetDepthStencilView();

    // レンダーターゲットを変更（shadowMapRT）
    context->ClearRenderTargetView(rtv, SimpleMath::Color(1.0f, 1.0f, 1.0f, 1.0f));
    context->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
    context->OMSetRenderTargets(1, &rtv, dsv);

    // ビューポートを設定
    D3D11_VIEWPORT vp = { 0.0f, 0.0f, SHADOWMAP_SIZE, SHADOWMAP_SIZE, 0.0f, 1.0f };
    context->RSSetViewports(1, &vp);

    // ビュー行列
    view = m_debugCamera->GetCameraMatrix();

    // プロジェクション行列
    proj = SimpleMath::Matrix::CreatePerspectiveFieldOfView(
        XMConvertToRadians(45.0f), 1280.0f / 720.0f, 1.0f, 100.0f);

    // グリッドの床の描画
    //m_gridFloor->Render(context, view, proj);

    // 床の描画
    world = SimpleMath::Matrix::Identity;
    m_floorModel->Draw(context, gameContext.commonStates, world, view, proj, false, [&]()
        {
            context->VSSetShader(m_renderShadowMapVS.Get(), nullptr, 0);
            context->PSSetShader(m_renderShadowMapPS.Get(), nullptr, 0);
        }
    );

    // 猿の描画
    world = SimpleMath::Matrix::CreateRotationY(m_monkeyRotationY)
          * SimpleMath::Matrix::CreateTranslation(m_monkeyPosition);
    m_monkeyModel->Draw(context, gameContext.commonStates, world, view, proj, false, [&]()
        {
            context->VSSetShader(m_renderShadowMapVS.Get(), nullptr, 0);
            context->PSSetShader(m_renderShadowMapPS.Get(), nullptr, 0);
        }
    );

    // ============================================================================== //
    // Pass2
    // ============================================================================== //

    // ------------------------------------------------------------------------------ //
    // レンダーターゲットを元に戻す
    // ------------------------------------------------------------------------------ //
    auto renderTarget = gameContext.deviceResources.GetRenderTargetView();
    auto depthStencil = gameContext.deviceResources.GetDepthStencilView();

    context->ClearRenderTargetView(renderTarget, Colors::CornflowerBlue);
    context->ClearDepthStencilView(depthStencil, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    context->OMSetRenderTargets(1, &renderTarget, depthStencil);

    // ビューポートを設定
    D3D11_VIEWPORT viewport = { 0.0f, 0.0f, 1280.0f, 720.0f, 0.0f, 1.0f };
    context->RSSetViewports(1, &viewport);

    m_spriteBatch->Begin();

    RECT rect = { 0, 0, 500, 500 };
    m_spriteBatch->Draw(srv, rect);

    m_spriteBatch->End();
}

// シーン切り替え時に呼び出される関数
void ShaderTestScene::OnEnter(GameContext& gameContext)
{
    auto device = gameContext.deviceResources.GetD3DDevice();
    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    // スプライトバッチの作成
    m_spriteBatch = std::make_unique<SpriteBatch>(context);

    // デバッグカメラの作成
    m_debugCamera = std::make_unique<Imase::DebugCamera>(1280, 720);

    // グリッドの床の作成
    m_gridFloor = std::make_unique<Imase::GridFloor>(device, context, &gameContext.commonStates);

    // ----- モデルデータの読み込み ----- //
    EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");

    // 床のモデルの読み込み
    m_floorModel = Model::CreateFromCMO(device, L"Resources/Models/Floor.cmo", fx);

    // 猿のモデルの読み込み
    m_monkeyModel = Model::CreateFromCMO(device, L"Resources/Models/Monkey.cmo", fx);

    // ----- シェーダーの読み込み＆作成 ----- //
    std::vector<uint8_t> vs_data, ps_data;

    // シャドウマップを作成するシェーダー　
    vs_data = DX::ReadData(L"Resources/Shaders/RenderShadowMapVS.cso");
    ps_data = DX::ReadData(L"Resources/Shaders/RenderShadowMapPS.cso");
    DX::ThrowIfFailed(
        device->CreateVertexShader(vs_data.data(), vs_data.size(),
            nullptr, m_renderShadowMapVS.ReleaseAndGetAddressOf())
    );
    DX::ThrowIfFailed(
        device->CreatePixelShader(ps_data.data(), ps_data.size(),
            nullptr, m_renderShadowMapPS.ReleaseAndGetAddressOf())
    );

    // ----- 定数バッファの作成 ----- //
    D3D11_BUFFER_DESC desc = {};
    desc.Usage = D3D11_USAGE_DYNAMIC;
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    desc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    desc.ByteWidth = sizeof(ConstantBufferPS);
    DX::ThrowIfFailed(
        device->CreateBuffer(&desc, nullptr, m_constantBufferPS.ReleaseAndGetAddressOf())
    );

    // シャドウマップのサイズ
    RECT rect = { 0, 0, SHADOWMAP_SIZE, SHADOWMAP_SIZE };

    // ----- シャドウマップ用のレンダーテクスチャの作成 ----- //
    m_shadowMapRT = std::make_unique<DX::RenderTexture>(DXGI_FORMAT_R32_FLOAT);
    m_shadowMapRT->SetDevice(device);
    m_shadowMapRT->SetWindow(rect);

    // ----- シャドウマップ用のデプスステンシルの作成 ----- //
    m_shadowMapDS = std::make_unique<Imase::DepthStencil>(DXGI_FORMAT_D32_FLOAT);
    m_shadowMapDS->SetDevice(device);
    m_shadowMapDS->SetWindow(rect);
}
