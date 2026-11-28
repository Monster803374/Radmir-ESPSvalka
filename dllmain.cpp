#include <windows.h>
#include <iostream>
#include <memory>

#include "plugin.h"

std::unique_ptr<c_plugin> g_plugin;

BOOL APIENTRY DllMain(HMODULE hModule, DWORD dwReason, LPVOID lpReserved)
{
    switch (dwReason)
    {
    case DLL_PROCESS_ATTACH:
        DisableThreadLibraryCalls(hModule);
        g_plugin = std::make_unique<c_plugin>(hModule);
        break;
    case DLL_PROCESS_DETACH:
        g_plugin.reset();
        break;
    }
    return TRUE;
}