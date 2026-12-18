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
#include <DirectXTK_Utilities/RenderTexture.h>
#include <ImaseLib/DepthStencil.h>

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

    // スプライトバッチ
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;

    // デバッグカメラ
    std::unique_ptr<Imase::DebugCamera> m_debugCamera;

    // グリッドの床
    std::unique_ptr<Imase::GridFloor> m_gridFloor;

    // 床のモデル
    std::unique_ptr<DirectX::Model> m_floorModel;

    // 猿のモデル
    std::unique_ptr<DirectX::Model> m_monkeyModel;

    // シャドウマップを作成するシェーダー
    Microsoft::WRL::ComPtr<ID3D11VertexShader> m_renderShadowMapVS;
    Microsoft::WRL::ComPtr<ID3D11PixelShader> m_renderShadowMapPS;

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

    // 猿の位置
    DirectX::SimpleMath::Vector3 m_monkeyPosition = { 0.0f, 0.0f, 0.0f };

    // 猿のY軸回転角（ラジアン）
    float m_monkeyRotationY = 0.0f;

    // シャドウマップのサイズ
    static constexpr int SHADOWMAP_SIZE = 1024;

    // シャドウマップ用（レンダーテクスチャ）
    std::unique_ptr<DX::RenderTexture> m_shadowMapRT;

    // シャドウマップ用（デプスステンシル）
    std::unique_ptr<Imase::DepthStencil> m_shadowMapDS;

};


