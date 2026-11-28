#pragma once

#include <windows.h>
#include <d3d9.h>
#include <iostream>
#include <string>

#include <MinHookWrapper.hpp>
#include <RakHook/rakhook.hpp>

#include <imgui.h>
#include <imgui_impl_win32.h>
#include <imgui_impl_dx9.h>

#pragma comment(lib, "d3d9.lib")

#include <Game/common.h>
#include <Game/CPad.h>
#include <Game/CCollision.h>
#include <Game/CPhysical.h>
#include <Game/CObject.h>
#include <Game/CPools.h>
#include <Game/CWorld.h>
#include <Game/CCamera.h>
#define GTASA_D3DDEVICE_PTR 0xC97C28


class c_plugin
{
public:
    c_plugin(HMODULE hmodule);
    ~c_plugin();

    static void attach_console();
    static void game_loop();
    static c_hook<void(*)()> game_loop_hook;

    // Direct3D & ImGui
    static void setup_d3d_hooks();
    static void render_gui();

private:
    HMODULE hmodule;
};

inline c_hook<void(*)()> c_plugin::game_loop_hook = { 0x561B10 };

namespace gui {
    inline HWND window = nullptr;
    inline bool setup = false;
    inline bool open = false;

    void SetupMenu(LPDIRECT3DDEVICE9 device) noexcept;
    void Render() noexcept;
}