#include "Mesh.h"
#include <limits>

bool Mesh::Initialize(ID3D11Device& device, const std::vector<Vertex>& vertices, const std::vector<std::uint16_t>& indices)
{
    if (vertices.empty() || indices.empty())
    {
        return false;
    }

    const UINT maxByteWidth = (std::numeric_limits<UINT>::max)();

    if (vertices.size() > maxByteWidth / sizeof(Vertex) ||
        indices.size() > maxByteWidth / sizeof(std::uint16_t))
    {
        return false;
    }

    for (const auto index : indices)
    {
        if (index >= vertices.size())
        {
            return false;
        }
    }

    Microsoft::WRL::ComPtr<ID3D11Buffer> vertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> indexBuffer;

    // Create Vertex Buffer
    D3D11_BUFFER_DESC bd = {};
    bd.Usage = D3D11_USAGE_DEFAULT;
    bd.ByteWidth = static_cast<UINT>(vertices.size() * sizeof(Vertex));
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;

    D3D11_SUBRESOURCE_DATA initData = {};
    initData.pSysMem = vertices.data();

    HRESULT hr = device.CreateBuffer(
        &bd,
        &initData,
        vertexBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Create Index Buffer
    D3D11_BUFFER_DESC ibd = {};
    ibd.Usage = D3D11_USAGE_DEFAULT;
    ibd.ByteWidth = static_cast<UINT>(indices.size() * sizeof(std::uint16_t));
    ibd.BindFlags = D3D11_BIND_INDEX_BUFFER;

    D3D11_SUBRESOURCE_DATA indexData = {};
    indexData.pSysMem = indices.data();

    hr = device.CreateBuffer(
        &ibd,
        &indexData,
        indexBuffer.GetAddressOf()
    );

    if (FAILED(hr))
    {
        return false;
    }

    // Store resources after successful initialization
    m_vertexBuffer = vertexBuffer;
    m_indexBuffer = indexBuffer;

    m_vertexCount = static_cast<UINT>(vertices.size());
    m_indexCount = static_cast<UINT>(indices.size());

    return true;
}

void Mesh::Bind(ID3D11DeviceContext& context) const
{
    UINT stride = sizeof(Vertex);
    UINT offset = 0;

    context.IASetVertexBuffers(
        0,
        1,
        m_vertexBuffer.GetAddressOf(),
        &stride,
        &offset
    );

    context.IASetIndexBuffer(
        m_indexBuffer.Get(),
        DXGI_FORMAT_R16_UINT,
        0
    );
}

UINT Mesh::GetVertexCount() const
{
    return m_vertexCount;
}

UINT Mesh::GetIndexCount() const
{
    return m_indexCount;
}