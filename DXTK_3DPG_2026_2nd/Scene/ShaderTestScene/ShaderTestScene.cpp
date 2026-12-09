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

    ImGui::Begin("ConstantBuffer");

    // ImGuiを使って、色を変更する
    std::vector<float> v;

    // ライトのディフューズ色
    v = { m_lightDiffuseColor.x, m_lightDiffuseColor.y, m_lightDiffuseColor.z };
    ImGui::ColorEdit3("LightDiffuseColor", v.data());
    m_lightDiffuseColor = { v[0], v[1], v[2] };

    // ライトのアンビエント色
    v = { m_lightAmbientColor.x, m_lightAmbientColor.y, m_lightAmbientColor.z };
    ImGui::ColorEdit3("LightAmbientColor", v.data());
    m_lightAmbientColor = { v[0], v[1], v[2] };

    // ポイントライトの色
    v = { m_pointLightColor.x, m_pointLightColor.y, m_pointLightColor.z };
    ImGui::ColorEdit3("PointLightColor", v.data());
    m_pointLightColor = { v[0], v[1], v[2] };

    // ポイントライトの位置
    v = { m_pointLightPosition.x, m_pointLightPosition.y, m_pointLightPosition.z };
    ImGui::DragFloat3("PointLightPosition", v.data(), 0.01f, -5.0f, 5.0f);
    m_pointLightPosition = { v[0], v[1], v[2] };

    // 減衰係数
    v = { m_atten1, m_atten2 };
    ImGui::DragFloat2("atten1 atten2", v.data(), 0.01f, 0.0f, 1.0f, "%.3f");
    m_atten1 = v[0];
    m_atten2 = v[1];

    // ギズモの表示領域を画面全体に設定
    ImGuiIO& io = ImGui::GetIO();
    ImGuizmo::SetRect(0, 0, io.DisplaySize.x, io.DisplaySize.y);

    // ギズモの大きさを調整
    ImGuizmo::SetGizmoSizeClipSpace(0.2f);

    // クォータニオンからギズモ用のワールド行列を作成
    SimpleMath::Matrix lightMatrix = SimpleMath::Matrix::CreateFromQuaternion(m_lightRotation);
    SimpleMath::Matrix viewGizmo = m_debugCamera->GetCameraMatrix();
    SimpleMath::Matrix projGizmo = m_projection;

    // ギズモの描画と操作
    ImGuizmo::Manipulate(
        &viewGizmo.m[0][0],
        &projGizmo.m[0][0],
        ImGuizmo::ROTATE,
        ImGuizmo::WORLD,
        &lightMatrix.m[0][0]
    );

    // 行列からクォータニオンに変換する
    m_lightRotation = SimpleMath::Quaternion::CreateFromRotationMatrix(lightMatrix);
    // ライトの初期方向「真下（0,-1,0)」とし、現在の回転を適用する
    SimpleMath::Vector3 defaultLightDirection = { 0.0f, -1.0f, 0.0f };
    m_lightDirection = SimpleMath::Vector3::Transform(defaultLightDirection, m_lightRotation);
    m_lightDirection.Normalize();

    // デバッグカメラの更新（ImGuiまたはImGuizmoの上ならカメラは動かない）
    m_debugCamera->Update(!(ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows) || (ImGuizmo::IsOver())));

    ImGui::End();

    // スペースキーで自作のシェーダーで描画するように切り替える
    if (gameContext.keyboardTracker.pressed.Space)
    {
        m_flag = !m_flag;
    }

    // ロボットの更新
    m_robot->Update(gameContext.timer.GetElapsedSeconds(), m_objCollision);

    debugRenderer.DrawText({ 0.0f, 0.0f }, L"ShaderTestScene");
}

// 描画
void ShaderTestScene::Render(GameContext& gameContext)
{
    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    // ----- 各行列の設定 ----- //
    SimpleMath::Matrix world;

    // ワールド行列（単位行列）
    world = SimpleMath::Matrix::Identity;

    // ビュー行列
    m_view = m_debugCamera->GetCameraMatrix();

    // プロジェクション行列
    RECT rect = gameContext.deviceResources.GetOutputSize();
    m_projection = SimpleMath::Matrix::CreatePerspectiveFieldOfView(
                                XMConvertToRadians(45.0f),
                                static_cast<float>(rect.right) / static_cast<float>(rect.bottom),
                                0.1f, 100.0f );

    // グリッドの床の描画
    //m_gridFloor->Render(context, view, m_projection);

    // 床の描画
    m_floorModel->Draw(context, gameContext.commonStates, world, m_view, m_projection, false, [&]()
        {
            // 深度ステンシルステートの設定（床用）
            context->OMSetDepthStencilState(m_depthStencilStateFloor.Get(), 0);
        }
    );

    // ロボットのエフェクトの更新
    m_robot->UpdateEffects([&](IEffect* effect)
        {
            auto basicEffect = dynamic_cast<BasicEffect*>(effect);
            if (basicEffect)
            {
                // 半透明の設定
                basicEffect->SetAlpha(0.3f);
            }
        }
    );

    // ロボットの影の描画
    SimpleMath::Plane plane(0.0f, 1.0f, 0.0f, 0.0f);
    m_robot->RenderShadow(m_lightDirection, plane, [&]()
        {
            // 深度ステンシルステートの設定（影用）
            context->OMSetDepthStencilState(m_depthStencilStateShadow.Get(), 1);
            // ブレンドステートの設定
            context->OMSetBlendState(gameContext.commonStates.AlphaBlend(), nullptr, 0xffffffff);
        }
    );

    // ロボットのエフェクトの更新
    m_robot->UpdateEffects([&](IEffect* effect)
        {
            auto basicEffect = dynamic_cast<BasicEffect*>(effect);
            if (basicEffect)
            {
                // 半透明の設定
                basicEffect->SetAlpha(1.0f);
            }
        }
    );

    // ロボットの描画
    m_robot->Render();

}

// シーン切り替え時に呼び出される関数
void ShaderTestScene::OnEnter(GameContext& gameContext)
{
    auto device = gameContext.deviceResources.GetD3DDevice();
    auto context = gameContext.deviceResources.GetD3DDeviceContext();

    // デバッグカメラの作成
    m_debugCamera = std::make_unique<Imase::DebugCamera>(1280, 720);

    // グリッドの床の作成
    m_gridFloor = std::make_unique<Imase::GridFloor>(device, context, &gameContext.commonStates);

    // サイコロのモデルの読み込み
    EffectFactory fx(device);
    fx.SetDirectory(L"Resources/Models");
    m_diceModel = Model::CreateFromCMO(device, L"Resources/Models/Dice.cmo", fx);

    // ライトの０番はON、１番と２番はOFFにする
    m_diceModel->UpdateEffects([&](IEffect* effect)
        {
            auto lights = dynamic_cast<IEffectLights*>(effect);
            if(lights)
            {
                lights->SetLightEnabled(1, false);
                lights->SetLightEnabled(2, false);
            }
        }
    );

    // 球のモデルの読み込み
    m_sphereModel = Model::CreateFromCMO(device, L"Resources/Models/Sphere.cmo", fx);

    m_diceModel->UpdateEffects([&](IEffect* effect)
        {
            // ライトの０番はON、１番と２番はOFFにする
            auto lights = dynamic_cast<IEffectLights*>(effect);
            if (lights)
            {
                lights->SetLightEnabled(1, false);
                lights->SetLightEnabled(2, false);
                lights->SetPerPixelLighting(true);
            }
            // フォグの設定
            auto fog = dynamic_cast<IEffectFog*>(effect);
            if (fog)
            {
                fog->SetFogEnabled(true);
                fog->SetFogColor(Colors::CornflowerBlue);
                fog->SetFogStart(3.0f);
                fog->SetFogEnd(30.0f);
            }
        }
    );

    // ----- 頂点シェーダーの作成 ----- //　
    std::vector<uint8_t> vs_data = DX::ReadData(L"Resources/Shaders/VertexShader.cso");
    DX::ThrowIfFailed(
        device->CreateVertexShader(vs_data.data(), vs_data.size(),
            nullptr, m_vertexShader.ReleaseAndGetAddressOf())
    );

    // ----- ピクセルシェーダーの作成 ----- //　
    std::vector<uint8_t> ps_data = DX::ReadData(L"Resources/Shaders/PixelShader.cso");
    DX::ThrowIfFailed(
        device->CreatePixelShader(ps_data.data(), ps_data.size(),
            nullptr, m_pixelShader.ReleaseAndGetAddressOf())
    );

    // ポイントライトのモデルの読み込み
    m_pointLightModel = Model::CreateFromCMO(device, L"Resources/Models/PointLight.cmo", fx);
    
    // エフェクトの更新
    m_pointLightModel->UpdateEffects([&](IEffect* effect)
        {
            // ライトは全てOFFにする
            auto lights = dynamic_cast<IEffectLights*>(effect);
            if (lights)
            {
                lights->SetLightEnabled(0, false);
                lights->SetLightEnabled(1, false);
                lights->SetLightEnabled(2, false);
            }
        }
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

    // 床のモデルの読み込み
    m_floorModel = Model::CreateFromCMO(device, L"Resources/Models/Floor.cmo", fx);

    // モデルデータから衝突判定用データを作成
    m_objCollision = std::make_unique<Imase::ObjCollision>("Resources/Models/Floor.obj");

    // ロボットの各パーツの読み込み
    m_modelRobots[static_cast<int>(Robot::Parts::LEG)] =
        Model::CreateFromCMO(device, L"Resources/Models/Leg.cmo", fx);
    m_modelRobots[static_cast<int>(Robot::Parts::BODY)] =
        Model::CreateFromCMO(device, L"Resources/Models/Body.cmo", fx);
    m_modelRobots[static_cast<int>(Robot::Parts::HEAD)] =
        Model::CreateFromCMO(device, L"Resources/Models/Head.cmo", fx);
    m_modelRobots[static_cast<int>(Robot::Parts::ARM_R)] =
        Model::CreateFromCMO(device, L"Resources/Models/Arm_R.cmo", fx);
    m_modelRobots[static_cast<int>(Robot::Parts::ARM_L)] =
        Model::CreateFromCMO(device, L"Resources/Models/Arm_L.cmo", fx);
    m_modelRobots[static_cast<int>(Robot::Parts::MISSILE)] =
        Model::CreateFromCMO(device, L"Resources/Models/Missile.cmo", fx);

    // ロボットの作成
    m_robot = std::make_unique<Robot>(gameContext, m_view, m_projection, m_modelRobots);

    // 深度ステンシルステートの作成
    {
        D3D11_DEPTH_STENCIL_DESC desc = {};

        desc.DepthEnable = TRUE;                                    // 深度値を使用する
        desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;           // 深度値の書き込みOK
        desc.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;               // 深度値以下ならOK

        desc.StencilEnable = TRUE;                                  // ステンシル値を使用する
        desc.StencilReadMask = D3D11_DEFAULT_STENCIL_READ_MASK;     // 0xff
        desc.StencilWriteMask = D3D11_DEFAULT_STENCIL_WRITE_MASK;   // 0xff

        desc.FrontFace.StencilFunc = D3D11_COMPARISON_EQUAL;        // ステンシル値と同じならOK
        desc.FrontFace.StencilPassOp = D3D11_STENCIL_OP_INCR_SAT;   // OKなら+1
        desc.FrontFace.StencilFailOp = D3D11_STENCIL_OP_KEEP;       // NGなら何もしない
        desc.FrontFace.StencilDepthFailOp = D3D11_STENCIL_OP_KEEP;  // 深度値でNGなら何もしない

        // 裏面も同じにする
        desc.BackFace = desc.FrontFace;

        DX::ThrowIfFailed(
            device->CreateDepthStencilState(&desc, m_depthStencilStateFloor.ReleaseAndGetAddressOf())
        );

        // ----- 影用 ----- //
        desc.DepthEnable = FALSE;                           // 深度値を使用しない
        desc.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;  // 深度値の書き込みNG

        // 裏面も同じにする
        desc.BackFace = desc.FrontFace;

        DX::ThrowIfFailed(
            device->CreateDepthStencilState(&desc, m_depthStencilStateShadow.ReleaseAndGetAddressOf())
        );
    }
}
