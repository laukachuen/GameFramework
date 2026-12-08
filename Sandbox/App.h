#pragma once
#include "Window.h"
#include "Timer.h"
#include <memory>
#include "GameStateManager.h"
#include "Texture.h"
#include "FrameBuffer.h"
#include "SoftwareRenderer.h"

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

    FrameBuffer m_frameBuffer;
    SoftwareRenderer m_softwareRenderer;

    GameStateManager m_gameStateMgr;

    Texture m_testTexture;
};