#pragma once

#include "GameState.h"
#include <memory>

class GameStateManager
{
private:
    std::unique_ptr<GameState> m_currentState;
    std::unique_ptr<GameState> m_pendingState;

    Keyboard& m_kbd;
    Graphics& m_gfx;

    FrameBuffer* m_frameBuffer = nullptr;
    SoftwareRenderer* m_softwareRenderer = nullptr;

    void ProcessPendingState()
    {
        if (m_pendingState)
        {
            if (m_currentState)
            {
                m_currentState->Finalize();
            }

            m_currentState = std::move(m_pendingState);

            if (m_currentState)
            {
                m_currentState->Initialize();
            }
        }
    }

public:
    GameStateManager(Keyboard& k, Graphics& g, FrameBuffer* frameBuffer = nullptr, SoftwareRenderer* softwareRenderer = nullptr)
        : m_kbd(k), m_gfx(g), m_frameBuffer(frameBuffer), m_softwareRenderer(softwareRenderer)
    {}

    Context GetContext()
    {
        return Context{ m_kbd, m_gfx, *this, m_frameBuffer, m_softwareRenderer };
    }

    void RequestStateChange(std::unique_ptr<GameState> nextState)
    {
        m_pendingState = std::move(nextState);
    }

    void Update(float dt)
    {
        if (m_currentState)
        {
            m_currentState->Update(dt);
        }
        ProcessPendingState();
    }

    void Draw()
    {
        if (m_currentState) 
        {
            m_currentState->Draw();
        }
    }
};