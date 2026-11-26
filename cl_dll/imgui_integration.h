#pragma once

#if defined(USE_IMGUI) && USE_IMGUI

void ImGui_Initialize();
void ImGui_Shutdown();
void ImGui_Toggle();
bool ImGui_IsVisible();
void ImGui_Frame(float time);

void ImGui_CreateServer();
void ImGui_MenuToggle();

void ImGui_Console_AddText(const char* text);

// Input handling
void ImGui_MouseEvent(int mstate);
void ImGui_KeyEvent(int key, int down);
void ImGui_CharEvent(int charcode);
void ImGui_SetMousePos(float x, float y);

#endif
