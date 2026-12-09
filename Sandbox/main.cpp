#include "App.h"
#include <exception>

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow)
{
    try
    {
        App app;
        return app.Run();
    }
    catch (const std::exception& e)
    {
        MessageBoxA(
            nullptr,
            e.what(),
            "Error",
            MB_OK | MB_ICONERROR
        );

        return -1;
    }
}