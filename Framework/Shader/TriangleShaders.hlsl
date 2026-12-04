Texture2D tex : register(t0);
SamplerState samplerState : register(s0);

cbuffer ConstantBuffer : register(b0)
{
    row_major float4x4 transform;
};

struct VSInput
{
    float3 position : POSITION;
    float2 uv : TEXCOORD;
};

struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
};

VSOutput VS_Main(VSInput input)
{
    VSOutput output;

    output.position = mul(float4(input.position, 1.0f), transform);
    output.uv = input.uv;

    return output;
}

float4 PS_Main(VSOutput input) : SV_TARGET
{
    return tex.Sample(samplerState, input.uv);
}