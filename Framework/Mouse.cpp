#include "Mouse.h"

int Mouse::GetX() const noexcept
{
    return m_x;
}

int Mouse::GetY() const noexcept
{
    return m_y;
}

int Mouse::GetDeltaX() const noexcept
{
    return m_deltaX;
}

int Mouse::GetDeltaY() const noexcept
{
    return m_deltaY;
}

bool Mouse::IsLeftPressed() const noexcept
{
    return m_isLeftPressed;
}

bool Mouse::IsRightPressed() const noexcept
{
    return m_isRightPressed;
}

bool Mouse::IsInWindow() const noexcept
{
    return m_isInWindow;
}

void Mouse::Update() noexcept
{
    m_deltaX = 0;
    m_deltaY = 0;
}

void Mouse::OnMouseMove(int x, int y) noexcept
{
    if (m_isInWindow)
    {
        m_deltaX += x - m_x;
        m_deltaY += y - m_y;
    }

    m_x = x;
    m_y = y;
}

void Mouse::OnMouseLeave() noexcept
{
    m_isInWindow = false;
}

void Mouse::OnMouseEnter() noexcept
{
    m_isInWindow = true;
}

void Mouse::OnLeftPressed() noexcept
{
    m_isLeftPressed = true;
}

void Mouse::OnLeftReleased() noexcept
{
    m_isLeftPressed = false;
}

void Mouse::OnRightPressed() noexcept
{
    m_isRightPressed = true;
}

void Mouse::OnRightReleased() noexcept
{
    m_isRightPressed = false;
}