#include "App.h"
#include <exception>
#include <objbase.h>

#pragma comment(lib, "ole32.lib")

int WINAPI wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ PWSTR pCmdLine, _In_ int nCmdShow)
{
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);

    if (FAILED(hr))
    {
        MessageBoxA(
            nullptr,
            "Failed to initialize COM.",
            "Error",
            MB_OK | MB_ICONERROR
        );

        return -1;
    }

    int exitCode = 0;

    try
    {
        App app;
        exitCode = app.Run();
    }
    catch (const std::exception& e)
    {
        MessageBoxA(
            nullptr,
            e.what(),
            "Error",
            MB_OK | MB_ICONERROR
        );

        exitCode = -1;
    }

    CoUninitialize();

    return exitCode;
}