Texture2D tex : register(t0);
SamplerState samplerState : register(s0);

cbuffer ConstantBuffer : register(b0)
{
    row_major float4x4 transform;
    row_major float4x4 world;
};

struct VSInput
{
    float3 position : POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
};

struct VSOutput
{
    float4 position : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
};

VSOutput VS_Main(VSInput input)
{
    VSOutput output;

    output.position = mul(float4(input.position, 1.0f), transform);
    output.uv = input.uv;
    output.normal = mul(float4(input.normal, 0.0f), world).xyz;

    return output;
}

float4 PS_Main(VSOutput input) : SV_TARGET
{
    return tex.Sample(samplerState, input.uv);
}