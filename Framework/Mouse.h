#pragma once

class Mouse
{
    friend class Window;

public:
    Mouse() = default;
    ~Mouse() = default;

    int GetX() const noexcept;
    int GetY() const noexcept;

    int GetDeltaX() const noexcept;
    int GetDeltaY() const noexcept;

    bool IsLeftPressed() const noexcept;
    bool IsRightPressed() const noexcept;
    bool IsInWindow() const noexcept;

    void Update() noexcept;

private:
    void OnMouseMove(int x, int y) noexcept;
    void OnMouseLeave() noexcept;
    void OnMouseEnter() noexcept;
    void OnLeftPressed() noexcept;
    void OnLeftReleased() noexcept;
    void OnRightPressed() noexcept;
    void OnRightReleased() noexcept;

private:
    int m_x = 0;
    int m_y = 0;

    int m_deltaX = 0;
    int m_deltaY = 0;

    bool m_isLeftPressed = false;
    bool m_isRightPressed = false;
    bool m_isInWindow = false;
};