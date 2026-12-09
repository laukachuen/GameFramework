#pragma once

#include <d3d11.h>
#include <wrl/client.h>
#include <vector>
#include <cstdint>
#include "Vertex.h"

class Mesh
{
public:
    Mesh() = default;
    ~Mesh() = default;

    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    bool Initialize(ID3D11Device& device, const std::vector<Vertex>& vertices, const std::vector<std::uint16_t>& indices);

    void Bind(ID3D11DeviceContext& context) const;

    UINT GetVertexCount() const;
    UINT GetIndexCount() const;

private:
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_vertexBuffer;
    Microsoft::WRL::ComPtr<ID3D11Buffer> m_indexBuffer;

    UINT m_vertexCount = 0;
    UINT m_indexCount = 0;
};