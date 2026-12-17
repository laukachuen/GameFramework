#include "Window.h"
#include <stdexcept>

Window::Window(int width, int height, const std::wstring& title)
    : m_width(width), m_height(height), m_hInstance(GetModuleHandle(nullptr))
{
    // Register Window Class
    WNDCLASSEXW wc = { 0 };
    wc.cbSize = sizeof(wc);
    wc.style = CS_OWNDC;
    wc.lpfnWndProc = HandleMsgSetup;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = m_hInstance;
    wc.hIcon = nullptr;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hbrBackground = nullptr;
    wc.lpszMenuName = nullptr;
    wc.lpszClassName = m_windowClassName.c_str();
    wc.hIconSm = nullptr;

    if (RegisterClassExW(&wc) == 0)
    {
        throw std::runtime_error("Failed to register window class.");
    }

    // Calculate window size based on the desired client area
    RECT wr = {};
    wr.right = m_width;
    wr.bottom = m_height;
    if (!AdjustWindowRect(&wr, WS_CAPTION | WS_MINIMIZEBOX | WS_SYSMENU, FALSE))
    {
        UnregisterClassW(m_windowClassName.c_str(), m_hInstance);

        throw std::runtime_error("Failed to adjust window rectangle.");
    }

    // Create window
    m_hWnd = CreateWindowExW(
        0,
        m_windowClassName.c_str(),
        title.c_str(),
        WS_CAPTION | WS_MINIMIZEBOX | WS_SYSMENU,
        CW_USEDEFAULT, CW_USEDEFAULT,
        wr.right - wr.left,
        wr.bottom - wr.top,
        nullptr,
        nullptr,
        m_hInstance,
        this
    );

    if (!m_hWnd)
    {
        UnregisterClassW(m_windowClassName.c_str(), m_hInstance);

        throw std::runtime_error("Failed to create window.");
    }

    ShowWindow(m_hWnd, SW_SHOWDEFAULT);

    // Initialize Graphics
    try
    {
        m_pGfx = std::make_unique<Graphics>(m_hWnd, m_width, m_height);
    }
    catch (...)
    {
        m_pGfx.reset();

        DestroyWindow(m_hWnd);
        UnregisterClassW(m_windowClassName.c_str(), m_hInstance);

        throw;
    }
}

Window::~Window()
{
    // Release Graphics before destroying the window
    m_pGfx.reset();

    DestroyWindow(m_hWnd);
    UnregisterClassW(m_windowClassName.c_str(), m_hInstance);
}

bool Window::ProcessMessages()
{
    MSG msg;
    
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
    {
        if (msg.message == WM_QUIT)
        {
            return false;
        }

        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return true;
}

LRESULT CALLBACK Window::HandleMsgSetup(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
    if (msg == WM_NCCREATE)
    {
        // Retrieve the Window instance passed to CreateWindowExW
        const CREATESTRUCTW* const pCreate = reinterpret_cast<CREATESTRUCTW*>(lParam);
        Window* const pWnd = static_cast<Window*>(pCreate->lpCreateParams);

        // Store the instance pointer and redirect subsequent messages
        SetWindowLongPtrW(hWnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(pWnd));
        SetWindowLongPtrW(hWnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Window::HandleMsgThunk));

        return pWnd->HandleMsg(hWnd, msg, wParam, lParam);
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

LRESULT CALLBACK Window::HandleMsgThunk(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
    // Forward messages to the associated Window instance
    Window* const pWnd = reinterpret_cast<Window*>(GetWindowLongPtrW(hWnd, GWLP_USERDATA));

    return pWnd->HandleMsg(hWnd, msg, wParam, lParam);
}

LRESULT Window::HandleMsg(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) noexcept
{
    switch (msg)
    {
    case WM_CLOSE:
        PostQuitMessage(0);
        return 0;

        // Keyboard messages
    case WM_KEYDOWN:
    case WM_SYSKEYDOWN:
        // Ignore auto-repeated key presses
        if (!(lParam & 0x40000000))
        {
            kbd.OnKeyPressed(static_cast<unsigned char>(wParam));
        }
        return 0;

    case WM_KEYUP:
    case WM_SYSKEYUP:
        kbd.OnKeyReleased(static_cast<unsigned char>(wParam));
        return 0;

    case WM_KILLFOCUS:
        kbd.ClearState();
        return 0;

        // Mouse messages
    case WM_MOUSEMOVE:
    {
        const POINTS pt = MAKEPOINTS(lParam);

        if (pt.x >= 0 && pt.x < m_width && pt.y >= 0 && pt.y < m_height)
        {
            mouse.OnMouseMove(pt.x, pt.y);
            if (!mouse.IsInWindow())
            {
                SetCapture(hWnd);
                mouse.OnMouseEnter();
            }
        }
        else
        {
            // Continue tracking the mouse outside the window while dragging
            if (wParam & (MK_LBUTTON | MK_RBUTTON))
            {
                mouse.OnMouseMove(pt.x, pt.y);
            }
            else
            {
                ReleaseCapture();
                mouse.OnMouseLeave();
            }
        }
        return 0;
    }
    case WM_LBUTTONDOWN:
        mouse.OnLeftPressed();
        return 0;
    case WM_LBUTTONUP:
        mouse.OnLeftReleased();
        return 0;
    case WM_RBUTTONDOWN:
        mouse.OnRightPressed();
        return 0;
    case WM_RBUTTONUP:
        mouse.OnRightReleased();
        return 0;
    }

    return DefWindowProcW(hWnd, msg, wParam, lParam);
}