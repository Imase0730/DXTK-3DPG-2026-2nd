//--------------------------------------------------------------------------------------
// File: ShaderTestScene.h
//
// シェーダーをテストするシーン
//
// Date: 2026.4.13
// Author: Hideyasu Imase
//--------------------------------------------------------------------------------------
#pragma once

#include "ImaseLib/SceneManager.h"
#include "GameContext.h"
#include "../SceneId.h"
#include <ImaseLib/DebugCamera.h>
#include <ImaseLib/GridFloor.h>
#include <ImaseLib/ObjCollision.h>
#include "Robot.h"

class ShaderTestScene : public Imase::SceneBase<SceneId, GameContext>
{
public:

    // 更新
    void Update(Imase::ISceneController<SceneId>& sceneController, GameContext& gameContext) override;

    // 描画
    void Render(GameContext& gameContext) override;

    // シーン切り替え時に呼び出される関数
    void OnEnter(GameContext& gameContext) override;

private:

    // ビュー行列
    DirectX::SimpleMath::Matrix m_view;

    // プロジェクション行列
    DirectX::SimpleMath::Matrix m_projection;

    // デバッグカメラ
    std::unique_ptr<Imase::DebugCamera> m_debugCamera;

    // グリッドの床
    std::unique_ptr<Imase::GridFloor> m_gridFloor;

    // ライトの回転クォータニオン
    DirectX::SimpleMath::Quaternion m_lightRotation;

    // ライトの方向
    DirectX::SimpleMath::Vector3 m_lightDirection;

    // ライトのディフューズ色
    DirectX::SimpleMath::Color m_lightDiffuseColor = { 1.0f, 1.0f, 1.0f, 1.0f };

    // ライトのアンビエント色
    DirectX::SimpleMath::Color m_lightAmbientColor = { 1.0f, 1.0f, 1.0f, 1.0f };

    // サイコロのモデル
    std::unique_ptr<DirectX::Model> m_diceModel;

    // 頂点シェーダー
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_vertexShader;

    // ピクセルシェーダー
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_pixelShader;

    // モデルを自作のシェーダーで描画するように切り替えるフラグ
    bool m_flag = false;

    // 球のモデル
    std::unique_ptr<DirectX::Model> m_sphereModel;

    // ポイントライトのモデル
    std::unique_ptr<DirectX::Model> m_pointLightModel;

    // ポイントライトの位置
    DirectX::SimpleMath::Vector3 m_pointLightPosition = { 0.0f, 2.0f, 0.0f };

    // ポイントライトの色
    DirectX::SimpleMath::Color m_pointLightColor = { 1.0f, 1.0f, 1.0f, 1.0f };

    // 定数バッファ（ポイントライト用）
    struct ConstantBufferPS
    {
        float atten1;                           // 線形減衰係数
        float atten2;                           // ２次減衰係数
        float padding1;
        float padding2;
        DirectX::XMFLOAT4 pointLightPosition;   // ポイントライトの位置
        DirectX::XMFLOAT4 pointLightColor;      // ポイントライトの色
    };

    // 定数バッファ（ポイントライト用）
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_constantBufferPS;

    // 線形減衰係数
    float m_atten1 = 0.0f;

    // ２次減衰係数
    float m_atten2 = 1.0f;

    // 床のモデル
    std::unique_ptr<DirectX::Model> m_floorModel;

    // モデルデータの衝突判定
    std::unique_ptr<Imase::ObjCollision> m_objCollision;

    // ロボットの各パーツのモデルハンドル
    std::array<std::unique_ptr<DirectX::Model>, Robot::PARTS_CNT> m_modelRobots;

    // ロボットのオブジェクトへのユニークポインタ
    std::unique_ptr<Robot> m_robot;

    // 深度ステンシルステート（床用）
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_depthStencilStateFloor;

    // 深度ステンシルステート（影用）
    Microsoft::WRL::ComPtr<ID3D11DepthStencilState> m_depthStencilStateShadow;

};


