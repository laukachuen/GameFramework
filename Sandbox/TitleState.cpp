#include "TitleState.h"
#include "GameplayState.h"

#include "Keyboard.h"
#include "GameStateManager.h"
#include "FrameBuffer.h"
#include "SoftwareRenderer.h"
#include <Windows.h>

#include <memory>

TitleState::TitleState(Context context)
    : GameState(context)
{}

TitleState::~TitleState() = default;

void TitleState::Initialize()
{
    m_test.Load(L"Assets/Sprites/Test.bmp");
    m_font.Load("Assets/Fonts/kenney_kenney-fonts/Fonts/Kenney Mini Square Mono.ttf", 64);
}

void TitleState::Update(float dt)
{
    if (m_context.kbd.IsKeyTriggered(VK_SPACE))
    {
        m_context.gameStateMgr.RequestStateChange(std::make_unique<GameplayState>(m_context));
    }
}

void TitleState::Draw()
{
    m_context.frameBuffer->Clear(Color::Black());
    m_context.softwareRenderer->DrawImage(m_test, 100, 100);
    m_context.softwareRenderer->DrawString(m_font, "Hello World", 200, 200, Color::Blue());
}

void TitleState::Finalize()
{

}