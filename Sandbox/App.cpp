#include "App.h"
#include "TitleState.h"
#include "Transform.h"

#include <memory>
#include <stdexcept>
#include <vector>
#include <cstdint>

App::App()
    : m_wnd(SCREEN_WIDTH, SCREEN_HEIGHT, L"My Custom Game Framework")
    , m_camera(static_cast<float>(SCREEN_WIDTH) / SCREEN_HEIGHT)
    , m_frameBuffer(SCREEN_WIDTH, SCREEN_HEIGHT)
    , m_softwareRenderer(m_frameBuffer)
    , m_gameStateMgr(m_wnd.kbd, m_wnd.Gfx(), &m_frameBuffer, &m_softwareRenderer)
{
    m_gameStateMgr.RequestStateChange(std::make_unique<TitleState>(m_gameStateMgr.GetContext()));
    
    if (!m_testTexture.Load(
        m_wnd.Gfx().GetDevice(), 
        L"Assets/Sprites/Test.bmp"))
    {
        throw std::runtime_error("Failed to load test texture.");
    }

    if (!m_frameBufferPresenter.Initialize(
        m_wnd.Gfx().GetDevice(), 
        m_frameBuffer.GetWidth(), 
        m_frameBuffer.GetHeight(), 
        L"../Framework/Shader/"))
    {
        throw std::runtime_error("Failed to initialize FrameBufferPresenter.");
    }

    if (!m_renderer3D.Initialize(m_wnd.Gfx().GetDevice()))
    {
        throw std::runtime_error("Failed to initialize Renderer3D.");
    }

    const std::vector<Vertex> vertices =
    {
        // Front face
        { -0.5f,  0.5f, -0.5f,    0.0f, 0.0f,     0.0f,  0.0f, -1.0f },
        {  0.5f,  0.5f, -0.5f,    1.0f, 0.0f,     0.0f,  0.0f, -1.0f },
        { -0.5f, -0.5f, -0.5f,    0.0f, 1.0f,     0.0f,  0.0f, -1.0f },
        {  0.5f, -0.5f, -0.5f,    1.0f, 1.0f,     0.0f,  0.0f, -1.0f },
                                                        
        // Back face                                    
        {  0.5f,  0.5f,  0.5f,    0.0f, 0.0f,     0.0f,  0.0f,  1.0f },
        { -0.5f,  0.5f,  0.5f,    1.0f, 0.0f,     0.0f,  0.0f,  1.0f },
        {  0.5f, -0.5f,  0.5f,    0.0f, 1.0f,     0.0f,  0.0f,  1.0f },
        { -0.5f, -0.5f,  0.5f,    1.0f, 1.0f,     0.0f,  0.0f,  1.0f },
                                                        
        // Left face                                    
        { -0.5f,  0.5f,  0.5f,    0.0f, 0.0f,    -1.0f,  0.0f,  0.0f },
        { -0.5f,  0.5f, -0.5f,    1.0f, 0.0f,    -1.0f,  0.0f,  0.0f },
        { -0.5f, -0.5f,  0.5f,    0.0f, 1.0f,    -1.0f,  0.0f,  0.0f },
        { -0.5f, -0.5f, -0.5f,    1.0f, 1.0f,    -1.0f,  0.0f,  0.0f },
                                                                
        // Right face                                           
        {  0.5f,  0.5f, -0.5f,    0.0f, 0.0f,     1.0f,  0.0f,  0.0f },
        {  0.5f,  0.5f,  0.5f,    1.0f, 0.0f,     1.0f,  0.0f,  0.0f },
        {  0.5f, -0.5f, -0.5f,    0.0f, 1.0f,     1.0f,  0.0f,  0.0f },
        {  0.5f, -0.5f,  0.5f,    1.0f, 1.0f,     1.0f,  0.0f,  0.0f },
                                                                
        // Top face                                             
        { -0.5f,  0.5f,  0.5f,    0.0f, 0.0f,     0.0f,  1.0f,  0.0f },
        {  0.5f,  0.5f,  0.5f,    1.0f, 0.0f,     0.0f,  1.0f,  0.0f },
        { -0.5f,  0.5f, -0.5f,    0.0f, 1.0f,     0.0f,  1.0f,  0.0f },
        {  0.5f,  0.5f, -0.5f,    1.0f, 1.0f,     0.0f,  1.0f,  0.0f },
                                                  
        // Bottom face                            
        { -0.5f, -0.5f, -0.5f,    0.0f, 0.0f,     0.0f, -1.0f,  0.0f },
        {  0.5f, -0.5f, -0.5f,    1.0f, 0.0f,     0.0f, -1.0f,  0.0f },
        { -0.5f, -0.5f,  0.5f,    0.0f, 1.0f,     0.0f, -1.0f,  0.0f },
        {  0.5f, -0.5f,  0.5f,    1.0f, 1.0f,     0.0f, -1.0f,  0.0f }
    };

    const std::vector<std::uint16_t> indices =
    {
         0,  1,  2,   1,  3,  2,
         4,  5,  6,   5,  7,  6,
         8,  9, 10,   9, 11, 10,
        12, 13, 14,  13, 15, 14,
        16, 17, 18,  17, 19, 18,
        20, 21, 22,  21, 23, 22
    };

    if (!m_cubeMesh.Initialize(
        m_wnd.Gfx().GetDevice(),
        vertices,
        indices))
    {
        throw std::runtime_error("Failed to initialize cube mesh.");
    }

    const std::vector<D3D11_INPUT_ELEMENT_DESC> layout =
    {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0,  D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0 }
    };

    if (!m_testShader.Initialize(
        m_wnd.Gfx().GetDevice(),
        L"../Framework/Shader/TriangleShaders.hlsl",
        layout))
    {
        throw std::runtime_error("Failed to initialize test shader.");
    }
}

int App::Run()
{
    while (true)
    {
        // Process all Windows OS messages first
        if (!m_wnd.ProcessMessages())
        {
            // If WM_QUIT is received, exit the loop with standard exit code
            return 0;
        }

        // Get the exact elapsed time since the last frame (deltaTime)
        float dt = m_timer.Mark();

        // Update game simulation and then render graphics
        Update(dt);
        Render();
    }
}

void App::Update(float dt)
{
    m_gameStateMgr.Update(dt);

    constexpr float moveSpeed = 1.0f;
    constexpr float rotateSpeed = DirectX::XMConvertToRadians(20.0f);

    const float moveStep = moveSpeed * dt;
    const float rotateStep = rotateSpeed * dt;

    // Translation
    if (m_wnd.kbd.IsKeyHeld('I'))
    {
        m_camera.MoveLocal(0.0f, 0.0f, moveStep);
    }

    if (m_wnd.kbd.IsKeyHeld('K'))
    {
        m_camera.MoveLocal(0.0f, 0.0f, -moveStep);
    }

    if (m_wnd.kbd.IsKeyHeld('J'))
    {
        m_camera.MoveLocal(-moveStep, 0.0f, 0.0f);
    }

    if (m_wnd.kbd.IsKeyHeld('L'))
    {
        m_camera.MoveLocal(moveStep, 0.0f, 0.0f);
    }

    // Keyboard Rotation
    if (m_wnd.kbd.IsKeyHeld(VK_LEFT))
    {
        m_camera.Rotate(0.0f, -rotateStep);
    }

    if (m_wnd.kbd.IsKeyHeld(VK_RIGHT))
    {
        m_camera.Rotate(0.0f, rotateStep);
    }

    if (m_wnd.kbd.IsKeyHeld(VK_UP))
    {
        m_camera.Rotate(-rotateStep, 0.0f);
    }

    if (m_wnd.kbd.IsKeyHeld(VK_DOWN))
    {
        m_camera.Rotate(rotateStep, 0.0f);
    }

    // Mouse Rotation
    constexpr float mouseSensitivity = DirectX::XMConvertToRadians(0.15f);

    if (m_wnd.mouse.IsRightPressed())
    {
        m_camera.Rotate(
            m_wnd.mouse.GetDeltaY() * mouseSensitivity,
            m_wnd.mouse.GetDeltaX() * mouseSensitivity
        );
    }

    m_wnd.kbd.Update();
    m_wnd.mouse.Update();
}

void App::Render()
{
    m_wnd.Gfx().BeginFrame(0.0f, 0.0f, 0.0f);

    m_gameStateMgr.Draw();

    ID3D11DeviceContext& context = m_wnd.Gfx().GetDeviceContext();

    // Software rendering
    m_wnd.Gfx().BindBackBuffer(false);

    m_frameBufferPresenter.Present(context, m_frameBuffer);

    // Hardware rendering
    m_wnd.Gfx().BindBackBuffer(true);

    m_renderer3D.SetCamera(context, m_camera);
    m_renderer3D.SetDirectionalLight(context, m_directionalLight);

    Transform transform;
    transform.SetScale(0.5f, 0.5f, 0.5f);
    transform.SetRotation(DirectX::XM_PIDIV4, DirectX::XM_PIDIV4, 0.0f);

    // Near cube
    transform.SetPosition(-0.15f, 0.0f, 0.0f);
    m_renderer3D.DrawGeometry(context, m_cubeMesh, m_testTexture, m_testShader, transform);

    // Far cube
    transform.SetPosition(0.15f, 0.0f, 1.0f);
    m_renderer3D.DrawGeometry(context, m_cubeMesh, m_testTexture, m_testShader, transform);

    // Additional test geometry
    for (int z = 2; z <= 6; z += 2)
    {
        for (int x = -2; x <= 2; x += 2)
        {
            transform.SetPosition(static_cast<float>(x), -0.75f, static_cast<float>(z));

            m_renderer3D.DrawGeometry(context, m_cubeMesh, m_testTexture, m_testShader, transform);
        }
    }

    m_wnd.Gfx().EndFrame();
}