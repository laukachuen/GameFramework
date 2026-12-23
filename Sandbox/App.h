#pragma once
#include "Window.h"
#include "Timer.h"
#include "GameStateManager.h"
#include "Texture.h"
#include "FrameBuffer.h"
#include "SoftwareRenderer.h"
#include "FrameBufferPresenter.h"
#include "Mesh.h"
#include "Shader.h"
#include "Camera.h"
#include "DirectionalLight.h"
#include "Renderer3D.h"

class App
{
public:
    App();
    ~App() = default;

    // Prevent copying to maintain strict resource ownership
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    // The actual infinite loop that runs the game
    int Run();

private:
    // Core game loop stages
    void Update(float dt);
    void Render();

private:
    static constexpr int SCREEN_WIDTH = 800;
    static constexpr int SCREEN_HEIGHT = 600;

    Window m_wnd;                                 
    Timer m_timer;
    Camera m_camera;
    DirectionalLight m_directionalLight;


    FrameBuffer m_frameBuffer;
    SoftwareRenderer m_softwareRenderer;
    FrameBufferPresenter m_frameBufferPresenter;

    Renderer3D m_renderer3D;

    GameStateManager m_gameStateMgr;

    Texture m_testTexture;
    Mesh m_cubeMesh;
    Shader m_testShader;
};