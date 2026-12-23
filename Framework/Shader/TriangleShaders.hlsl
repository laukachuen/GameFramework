Texture2D tex : register(t0);
SamplerState samplerState : register(s0);

cbuffer ObjectConstantBuffer : register(b0)
{
    row_major float4x4 world;
    row_major float4x4 normalMatrix;
};

cbuffer LightConstantBuffer : register(b1)
{
    float3 lightDirectionToLight;
    float lightIntensity;

    float3 lightColor;
    float lightPadding;
};

cbuffer CameraConstantBuffer : register(b2)
{
    row_major float4x4 viewProjection;
    float4 cameraPosition;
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
    float3 worldPosition : TEXCOORD1;
};

VSOutput VS_Main(VSInput input)
{
    VSOutput output;

    float4 worldPosition = mul(float4(input.position, 1.0f), world);

    output.position = mul(worldPosition, viewProjection);
    output.uv = input.uv;
    output.normal = mul(float4(input.normal, 0.0f), normalMatrix).xyz;
    output.worldPosition = worldPosition.xyz;

    return output;
}

float4 PS_Main(VSOutput input) : SV_TARGET
{
    float4 textureColor = tex.Sample(samplerState, input.uv);

    float3 normal = normalize(input.normal);
    float3 directionToLight = normalize(lightDirectionToLight);
    float3 viewDirection = normalize(cameraPosition.xyz - input.worldPosition);
    float3 reflectDirection = reflect(-directionToLight, normal);

    // Ambient
    float ambient = 0.2f;

    // Diffuse
    float diffuse = max(dot(normal, directionToLight), 0.0f);

    // Specular
    float specularStrength = 1.0f;
    float shininess = 16.0f;
    float specular = 0.0f;

    if (diffuse > 0.0f)
    {
        specular = pow(max(dot(reflectDirection, viewDirection), 0.0f), shininess) * specularStrength;
    }

    // Combine lighting
    float3 lighting = saturate(ambient + lightColor * diffuse * lightIntensity);

    float3 finalColor = textureColor.rgb * lighting + lightColor * specular * lightIntensity;

    return float4(saturate(finalColor), textureColor.a);
}