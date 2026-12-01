struct PSInput
{
    float4 PositionPS : SV_Position;
};

float4 main(PSInput pin) : SV_TARGET0
{
    return pin.PositionPS.z;
}
