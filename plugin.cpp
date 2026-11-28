#include "plugin.h"
#include <samp.h>
#include <cmath>
#include <cstdint>
#include <string>
#include "includes.h"

#pragma comment(lib, "ImGui.lib")

typedef HRESULT(APIENTRY* Present_t)(LPDIRECT3DDEVICE9 pDevice, const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride, const RGNDATA* pDirtyRegion);
typedef HRESULT(APIENTRY* Reset_t)(LPDIRECT3DDEVICE9 pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters);
typedef BOOL(WINAPI* SetCursorPos_t)(int X, int Y);
typedef UINT(WINAPI* GetRawInputData_t)(HRAWINPUT hRawInput, UINT uiCommand, LPVOID pData, PUINT pcbSize, UINT cbSizeHeader);

static Present_t         oPresent = nullptr;
static Reset_t           oReset = nullptr;
static SetCursorPos_t    SetCursorPosOriginal = nullptr;
static GetRawInputData_t GetRawInputDataOriginal = nullptr;
static WNDPROC           oWndProc = nullptr;

static bool svalka = false;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

BOOL WINAPI SetCursorPosHook(int X, int Y) noexcept {
    if (gui::open)
        return TRUE;
    return SetCursorPosOriginal(X, Y);
}

UINT WINAPI GetRawInputDataHook(HRAWINPUT hRawInput, UINT uiCommand, LPVOID pData, PUINT pcbSize, UINT cbSizeHeader) noexcept {
    UINT result = GetRawInputDataOriginal(hRawInput, uiCommand, pData, pcbSize, cbSizeHeader);

    if (gui::open && result != (UINT)-1 && pData != nullptr) {
        RAWINPUT* raw = static_cast<RAWINPUT*>(pData);
        if (raw->header.dwType == RIM_TYPEMOUSE) {
            raw->data.mouse.lLastX = 0;
            raw->data.mouse.lLastY = 0;
            raw->data.mouse.usButtonFlags = 0;
            raw->data.mouse.ulRawButtons = 0;
        }
    }
    return result;
}

LRESULT CALLBACK WindowProcess(HWND window, UINT message, WPARAM wideParam, LPARAM longParam) {
    if (GetAsyncKeyState(VK_END) & 1) {
        gui::open = !gui::open;

        if (gui::open) {
            ImGui::GetIO().MouseDrawCursor = true;
        }
        else {
            ImGui::GetIO().MouseDrawCursor = false;
            ImGui::SetMouseCursor(ImGuiMouseCursor_None);
        }
    }

    if (gui::open) {
        ImGui_ImplWin32_WndProcHandler(window, message, wideParam, longParam);

        switch (message) {
        case WM_MOUSEMOVE:
        case WM_LBUTTONDOWN: case WM_LBUTTONUP:
        case WM_RBUTTONDOWN: case WM_RBUTTONUP:
        case WM_MBUTTONDOWN: case WM_MBUTTONUP:
        case WM_MOUSEWHEEL:
            return 1L;
        }
    }

    return CallWindowProc(oWndProc, window, message, wideParam, longParam);
}

void SvalkaESP() {
    CPed* player = FindPlayerPed();
    if (!player)
        return;

    auto objectPool = CPools::ms_pObjectPool;
    if (!objectPool)
        return;

    ImDrawList* drawList = ImGui::GetBackgroundDrawList();
    if (!drawList)
        return;

    CVector playerPos = player->GetPosition();
    ImVec2 windowSize = ImGui::GetIO().DisplaySize;
    ImVec2 screenCenter = ImVec2(windowSize.x * 0.5f, windowSize.y * 0.5f);

    for (int i = 0; i < objectPool->m_nSize; ++i) {
        CObject* obj = objectPool->GetAt(i);
        if (!obj)
            continue;

        int modelId = obj->m_nModelIndex;
        std::string name;

        switch (modelId) {
        case 13922: name = (const char*)u8"Спутник"; break;
        case 13930: name = (const char*)u8"Гироскутер"; break;
        case 10828: name = (const char*)u8"Запчасти ноутбука"; break;
        case 10505: name = (const char*)u8"Ноутбук"; break;
        case 10706: name = (const char*)u8"Гоночное сиденье"; break;
        case 10723: name = (const char*)u8"Ноутбук Apple"; break;
        case 15411: name = (const char*)u8"Ключи"; break;
        case 13951: name = (const char*)u8"Запчасти к рулю AMG"; break;
        case 10719: name = (const char*)u8"Руль Nissan"; break;
        case 10718: name = (const char*)u8"Руль Mersedes"; break;
        case 10713: name = (const char*)u8"Золотой червонец"; break;
        case 16212: name = (const char*)u8"Мешочек"; break;
        case 16196: name = (const char*)u8"Игровая консоль"; break;
        case 10714: name = (const char*)u8"Золотые 50"; break;
        case 10712: name = (const char*)u8"Золотые 2 рубля"; break;
        case 10711: name = (const char*)u8"Золотой рубль"; break;
        default:
            continue;
        }

        CVector objectPos = obj->GetPosition();
        float dx = objectPos.x - playerPos.x;
        float dy = objectPos.y - playerPos.y;
        float dz = objectPos.z - playerPos.z;
        float distance = sqrtf(dx * dx + dy * dy + dz * dz);

        CVector screenPos;
        float w = 0.0f;
        float h = 0.0f;

        bool success = plugin::CallAndReturn<
            bool, 0x70CE30, CVector*, CVector*, float*, float*, bool, bool
        >(&objectPos, &screenPos, &w, &h, true, true);

        if (!success || screenPos.z <= 0.0f)
            continue;

        float boxSize = 80.0f / screenPos.z;
        if (boxSize < 8.0f) boxSize = 8.0f;
        if (boxSize > 60.0f) boxSize = 60.0f;

        float x1 = screenPos.x - boxSize * 0.5f;
        float y1 = screenPos.y - boxSize * 0.75f;
        float x2 = screenPos.x + boxSize * 0.5f;
        float y2 = screenPos.y + boxSize * 0.75f;

        drawList->AddRect(ImVec2(x1, y1), ImVec2(x2, y2), IM_COL32(255, 255, 0, 200), 0.0f, 0, 1.5f);
        drawList->AddLine(screenCenter, ImVec2(screenPos.x, screenPos.y), IM_COL32(0, 255, 255, 200), 1.0f);

        char text[128];
        sprintf_s(text, sizeof(text), "%s (%.1f m)", name.c_str(), distance);

        ImVec2 textSize = ImGui::CalcTextSize(text);
        drawList->AddText(
            ImVec2(screenPos.x - textSize.x * 0.5f, y1 - textSize.y - 2.0f),
            IM_COL32(255, 255, 255, 255),
            text
        );
    }
}

void gui::SetupMenu(LPDIRECT3DDEVICE9 device) noexcept {
    D3DDEVICE_CREATION_PARAMETERS params{};
    device->GetCreationParameters(&params);

    window = params.hFocusWindow;
    oWndProc = reinterpret_cast<WNDPROC>(SetWindowLongPtr(window, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(WindowProcess)));

    ImGui::CreateContext();
    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowRounding = 12.0f;
    style.ChildRounding = 10.0f;
    style.FrameRounding = 7.0f;
    style.PopupRounding = 8.0f;
    style.ScrollbarRounding = 8.0f;
    style.GrabRounding = 7.0f;

    style.WindowPadding = ImVec2(10, 10);
    style.FramePadding = ImVec2(12, 8);
    style.ItemSpacing = ImVec2(10, 8);

    style.WindowBorderSize = 0.0f;
    style.ChildBorderSize = 0.0f;
    style.FrameBorderSize = 0.0f;

    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;

    char winPath[MAX_PATH];
    GetWindowsDirectoryA(winPath, MAX_PATH);
    std::string fontPath = std::string(winPath) + "\\Fonts\\arial.ttf";
    io.Fonts->AddFontFromFileTTF(fontPath.c_str(), 18.0f, nullptr, io.Fonts->GetGlyphRangesCyrillic());

    ImGui_ImplWin32_Init(window);
    ImGui_ImplDX9_Init(device);

    setup = true;
}

void gui::Render() noexcept {
    ImGui_ImplDX9_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    if (open) {
        ImGui::SetNextWindowSize(ImVec2(700, 450), ImGuiCond_FirstUseEver);

        if (ImGui::Begin("California", &open, ImGuiWindowFlags_NoCollapse)) {
            static int currentTab = 0;

            ImGui::BeginChild("Sidebar", ImVec2(160, 0), true);
            ImGui::Text("CALIFORNIA");
            ImGui::Text("V1.0");
            ImGui::Separator();

            if (ImGui::Button("Main", ImVec2(140, 40)))
                currentTab = 0;

            if (ImGui::Button("Esp|Aim", ImVec2(140, 40)))
                currentTab = 5;

            ImGui::EndChild();
            ImGui::SameLine();

            ImGui::BeginChild("Content", ImVec2(0, 0), true);

            if (currentTab == 0) {
                ImGui::Text("Glav");
                ImGui::Separator();
                ImGui::Text("California Menu");
                ImGui::Text("Version: 1.0");
                ImGui::Spacing();
                ImGui::Text("click to kategory.");
            }

            if (currentTab == 5) {
                ImGui::Checkbox("Svalka ESP", &svalka);
                ImGui::Spacing();
            }

            ImGui::EndChild();
            ImGui::End();
        }
    }
    else {
        ImGui::SetMouseCursor(ImGuiMouseCursor_None);
        ImGui::GetIO().MouseDrawCursor = false;
    }

    if (svalka) {
        SvalkaESP();
    }

    ImGui::Render();
    ImGui_ImplDX9_RenderDrawData(ImGui::GetDrawData());
}

HRESULT APIENTRY hkReset(LPDIRECT3DDEVICE9 pDevice, D3DPRESENT_PARAMETERS* pPresentationParameters) {
    if (gui::setup) {
        ImGui_ImplDX9_InvalidateDeviceObjects();
    }

    HRESULT hr = oReset(pDevice, pPresentationParameters);

    if (SUCCEEDED(hr) && gui::setup) {
        ImGui_ImplDX9_CreateDeviceObjects();
    }
    return hr;
}

HRESULT APIENTRY hkPresent(LPDIRECT3DDEVICE9 pDevice, const RECT* pSourceRect, const RECT* pDestRect, HWND hDestWindowOverride, const RGNDATA* pDirtyRegion) {
    if (!gui::setup) {
        gui::SetupMenu(pDevice);
    }

    gui::Render();

    return oPresent(pDevice, pSourceRect, pDestRect, hDestWindowOverride, pDirtyRegion);
}

void c_plugin::setup_d3d_hooks() {
    IDirect3DDevice9* pDevice = *reinterpret_cast<IDirect3DDevice9**>(GTASA_D3DDEVICE_PTR);
    if (!pDevice) return;

    void** vTable = *reinterpret_cast<void***>(pDevice);

    MH_STATUS status = MH_Initialize();
    if (status == MH_OK || status == MH_ERROR_ALREADY_INITIALIZED) {
        MH_CreateHook(vTable[17], &hkPresent, reinterpret_cast<void**>(&oPresent));
        MH_CreateHook(vTable[16], &hkReset, reinterpret_cast<void**>(&oReset));

        HMODULE user32 = GetModuleHandleA("user32.dll");
        if (user32) {
            void* pSetCursorPos = (void*)GetProcAddress(user32, "SetCursorPos");
            if (pSetCursorPos) {
                MH_CreateHook(pSetCursorPos, &SetCursorPosHook, reinterpret_cast<void**>(&SetCursorPosOriginal));
            }

            void* pGetRawInputData = (void*)GetProcAddress(user32, "GetRawInputData");
            if (pGetRawInputData) {
                MH_CreateHook(pGetRawInputData, &GetRawInputDataHook, reinterpret_cast<void**>(&GetRawInputDataOriginal));
            }
        }

        MH_EnableHook(MH_ALL_HOOKS);
    }
}

void c_plugin::game_loop() {
    static bool initialized = false;

    if (!initialized) {
        if (c_chat::get()->ref() == nullptr)
            return game_loop_hook.call_original();

        initialized = true;
        setup_d3d_hooks();
    }

    return game_loop_hook.call_original();
}

void c_plugin::attach_console() {
    if (!AllocConsole())
        return;

    FILE* f;
    freopen_s(&f, "CONOUT$", "w", stdout);
    freopen_s(&f, "CONOUT$", "w", stderr);
    freopen_s(&f, "CONIN$", "r", stdin);
}

c_plugin::c_plugin(HMODULE hmodule) : hmodule(hmodule) {
    game_loop_hook.add(&c_plugin::game_loop);
}

c_plugin::~c_plugin() {
    MH_Uninitialize();
}