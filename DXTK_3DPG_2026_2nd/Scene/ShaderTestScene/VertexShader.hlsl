// 定数バッファ
cbuffer Parameters : register(b0)
{
    float4 DiffuseColor             : packoffset(c0);
    float3 EmissiveColor            : packoffset(c1);
    float3 SpecularColor            : packoffset(c2);
    float SpecularPower             : packoffset(c2.w);

    float3 LightDirection[3]        : packoffset(c3);
    float3 LightDiffuseColor[3]     : packoffset(c6);
    float3 LightSpecularColor[3]    : packoffset(c9);

    float3 EyePosition              : packoffset(c12);

    float3 FogColor                 : packoffset(c13);
    float4 FogVector                : packoffset(c14);

    float4x4 World                  : packoffset(c15);
    float3x3 WorldInverseTranspose  : packoffset(c19);
    float4x4 WorldViewProj          : packoffset(c22);
};

// 頂点シェーダーの入力用
struct VSInput
{
    float4 Position : SV_Position;
    float3 Normal   : NORMAL;
    float2 TexCoord : TEXCOORD;
    float4 Color    : COLOR;
};

// 頂点シェーダーの出力用
struct VSOutput
{
    float4 Position     : SV_POSITION;  // 位置
    float4 PositionWS   : TEXCOORD0;    // ワールド空間の位置＋フォグ係数
    float3 NormalWS     : TEXCOORD1;    // ワールド空間の法線
    float2 TexCoord     : TEXCOORD2;    // テクスチャ座標
};

VSOutput main(VSInput vin)
{
    VSOutput vout;

    // フォグ係数を算出
    float fogFactor = saturate(mul(vin.Position, FogVector));
    
    vout.Position = mul(vin.Position, WorldViewProj);
    vout.PositionWS = float4(mul(vin.Position, World).xyz, fogFactor);
    vout.NormalWS = mul(vin.Normal, WorldInverseTranspose);
    vout.TexCoord = vin.TexCoord;
   
    return vout;
}
