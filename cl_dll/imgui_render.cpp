#if defined(USE_IMGUI) && USE_IMGUI

#include <cstdlib>
#include <vector>
#include <string>

#include "imgui_integration.h"
#include "hud.h"
#include "cl_util.h"
#include "triangleapi.h"
#include "keydefs.h"

#include <imgui.h>
#include <backends/imgui_impl_opengl2.h>

// Global ImGui context
static bool g_ImGuiInitialized = false;
static bool g_ImGuiVisible = false;
static float g_LastFrameTime = 0.0f;

static bool g_ImGuiBackendInitialized = false;

static std::vector<std::string> g_ImGuiConsoleLines;
static std::vector<std::string> g_ImGuiConsoleHistory;
static int g_ImGuiConsoleHistoryPos = -1;
static bool g_ImGuiConsoleAutoScroll = true;
static bool g_ImGuiConsoleScrollToBottom = false;
static char g_ImGuiConsoleInputBuf[1024] = {0};

static bool g_ImGuiMenuVisible = false;
static bool g_ImGuiQuitConfirmVisible = false;

static bool g_ImGuiCreateServerVisible = false;
static std::vector<std::string> g_ImGuiCreateServerMaps;
static int g_ImGuiCreateServerSelectedMap = 0;
static int g_ImGuiCreateServerTab = 0;

void IN_SetVisibleMouse(bool visible);
void IgnoreNextMouseDelta();

static void ImGui_Console_Exec(const char* cmd)
{
	if (!cmd || !cmd[0])
		return;

	std::string line = "> ";
	line += cmd;
	line += "\n";
	g_ImGuiConsoleLines.push_back(line);
	g_ImGuiConsoleScrollToBottom = true;

	gEngfuncs.pfnClientCmd((char*)cmd);
}

static void ImGui_CreateServer_LoadMaps()
{
	g_ImGuiCreateServerMaps.clear();
	g_ImGuiCreateServerMaps.emplace_back("<Random Map>");

	char* pFile = (char*)gEngfuncs.COM_LoadFile("mapcycle.txt", 5, NULL);
	if (pFile)
	{
		char token[1024] = {0};
		char* p = pFile;
		while (p)
		{
			p = gEngfuncs.COM_ParseFile(p, token);
			if (!p || !token[0])
				break;
			g_ImGuiCreateServerMaps.emplace_back(token);
		}
		gEngfuncs.COM_FreeFile(pFile);
	}

	g_ImGuiCreateServerSelectedMap = 0;
}

void ImGui_CreateServer()
{
	if (!g_ImGuiInitialized)
		ImGui_Initialize();

	if (!g_ImGuiVisible)
	{
		g_ImGuiVisible = true;
		IN_SetVisibleMouse(true);
		IgnoreNextMouseDelta();
	}

	g_ImGuiCreateServerVisible = true;
	ImGui_CreateServer_LoadMaps();
}

void ImGui_Console_AddText(const char* text)
{
	if (!text)
		return;

	const char* p = text;
	if (*p == 1 || *p == 2)
		++p;

	if (*p == 0)
		return;

	g_ImGuiConsoleLines.emplace_back(p);
	g_ImGuiConsoleScrollToBottom = true;
}

void ImGui_Initialize()
{
	if (g_ImGuiInitialized)
		return;

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	
	ImGuiIO& io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.LogFilename = nullptr;
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	
	// Build font atlas
	io.Fonts->AddFontDefault();

	ImGui_ImplOpenGL2_Init();
	g_ImGuiBackendInitialized = true;
	
	g_ImGuiInitialized = true;
	gEngfuncs.Con_Printf("ImGui initialized successfully\n");
}

void ImGui_Shutdown()
{
	if (!g_ImGuiInitialized)
		return;

	if (g_ImGuiBackendInitialized)
	{
		ImGui_ImplOpenGL2_Shutdown();
		g_ImGuiBackendInitialized = false;
	}
	
	ImGui::DestroyContext();
	g_ImGuiInitialized = false;
	g_ImGuiVisible = false;
}

void ImGui_Toggle()
{
	if (!g_ImGuiInitialized)
		ImGui_Initialize();
		
	g_ImGuiVisible = !g_ImGuiVisible;
	IN_SetVisibleMouse(g_ImGuiVisible);
	IgnoreNextMouseDelta();
	gEngfuncs.Con_Printf("ImGui visibility: %s\n", g_ImGuiVisible ? "ON" : "OFF");
}

bool ImGui_IsVisible()
{
	return g_ImGuiInitialized && (g_ImGuiVisible || g_ImGuiMenuVisible || g_ImGuiCreateServerVisible);
}

void ImGui_MenuToggle()
{
	if (!g_ImGuiInitialized)
		ImGui_Initialize();

	g_ImGuiMenuVisible = !g_ImGuiMenuVisible;
	IN_SetVisibleMouse(g_ImGuiMenuVisible || g_ImGuiVisible || g_ImGuiCreateServerVisible);
	IgnoreNextMouseDelta();
}

void ImGui_Frame(float time)
{
	if (!g_ImGuiInitialized)
		return;
		
	ImGuiIO& io = ImGui::GetIO();
	io.MouseDrawCursor = ImGui_IsVisible();
	io.DisplaySize = ImVec2((float)ScreenWidth, (float)ScreenHeight);
	
	float deltaTime = time - g_LastFrameTime;
	if (deltaTime <= 0.0f || deltaTime > 1.0f)
		deltaTime = 1.0f / 60.0f;
	io.DeltaTime = deltaTime;
	g_LastFrameTime = time;
	
	// Update mouse position
	int mx, my;
	gEngfuncs.GetMousePosition(&mx, &my);
	io.AddMousePosEvent((float)mx, (float)my);

	ImGui_ImplOpenGL2_NewFrame();
	ImGui::NewFrame();
	
	if (g_ImGuiVisible)
	{
		ImGui::SetNextWindowSize(ImVec2(700, 400), ImGuiCond_FirstUseEver);
		ImGui::Begin("Console", &g_ImGuiVisible);

		if (ImGui::Button("Clear"))
		{
			g_ImGuiConsoleLines.clear();
		}
		ImGui::SameLine();
		ImGui::Checkbox("Auto-scroll", &g_ImGuiConsoleAutoScroll);

		ImGui::Separator();

		ImGui::BeginChild("##scroll", ImVec2(0, -ImGui::GetFrameHeightWithSpacing()), true);
		for (const std::string& s : g_ImGuiConsoleLines)
			ImGui::TextUnformatted(s.c_str());
		if (g_ImGuiConsoleScrollToBottom || (g_ImGuiConsoleAutoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY()))
			ImGui::SetScrollHereY(1.0f);
		g_ImGuiConsoleScrollToBottom = false;
		ImGui::EndChild();

		bool reclaim_focus = false;
		ImGuiInputTextFlags flags = ImGuiInputTextFlags_EnterReturnsTrue;
		if (ImGui::InputText("##input", g_ImGuiConsoleInputBuf, sizeof(g_ImGuiConsoleInputBuf), flags))
		{
			std::string cmd = g_ImGuiConsoleInputBuf;
			g_ImGuiConsoleInputBuf[0] = 0;
			if (!cmd.empty())
			{
				g_ImGuiConsoleHistory.push_back(cmd);
				g_ImGuiConsoleHistoryPos = -1;
				ImGui_Console_Exec(cmd.c_str());
			}
			reclaim_focus = true;
		}

		if (ImGui::IsItemFocused())
		{
			if (ImGui::IsKeyPressed(ImGuiKey_UpArrow))
			{
				if (!g_ImGuiConsoleHistory.empty())
				{
					if (g_ImGuiConsoleHistoryPos == -1)
						g_ImGuiConsoleHistoryPos = (int)g_ImGuiConsoleHistory.size() - 1;
					else if (g_ImGuiConsoleHistoryPos > 0)
						g_ImGuiConsoleHistoryPos--;
					strncpy(g_ImGuiConsoleInputBuf, g_ImGuiConsoleHistory[g_ImGuiConsoleHistoryPos].c_str(), sizeof(g_ImGuiConsoleInputBuf) - 1);
					g_ImGuiConsoleInputBuf[sizeof(g_ImGuiConsoleInputBuf) - 1] = 0;
					reclaim_focus = true;
				}
			}
			else if (ImGui::IsKeyPressed(ImGuiKey_DownArrow))
			{
				if (!g_ImGuiConsoleHistory.empty() && g_ImGuiConsoleHistoryPos != -1)
				{
					if (g_ImGuiConsoleHistoryPos < (int)g_ImGuiConsoleHistory.size() - 1)
						g_ImGuiConsoleHistoryPos++;
					else
						g_ImGuiConsoleHistoryPos = -1;
					if (g_ImGuiConsoleHistoryPos != -1)
						strncpy(g_ImGuiConsoleInputBuf, g_ImGuiConsoleHistory[g_ImGuiConsoleHistoryPos].c_str(), sizeof(g_ImGuiConsoleInputBuf) - 1);
					else
						g_ImGuiConsoleInputBuf[0] = 0;
					reclaim_focus = true;
				}
			}
		}

		if (reclaim_focus)
			ImGui::SetKeyboardFocusHere(-1);

		ImGui::End();
	}

	if (g_ImGuiMenuVisible)
	{
		ImGui::SetNextWindowPos(ImVec2(0, 0), ImGuiCond_Always);
		ImGui::SetNextWindowSize(io.DisplaySize, ImGuiCond_Always);
		ImGui::SetNextWindowBgAlpha(1.0f);
		ImGuiWindowFlags menuFlags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize;
		ImGui::Begin("Menu", &g_ImGuiMenuVisible, menuFlags);

		static int s_selected = 0;
		const float sideW = 260.0f;
		const float pad = 20.0f;
		ImGui::SetCursorPos(ImVec2(pad, pad));
		ImGui::BeginChild("##left", ImVec2(sideW, io.DisplaySize.y - pad * 2.0f), false);
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(12, 10));
		ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(0, 8));

		auto MenuItem = [&](const char* label, int idx)
		{
			if (idx == s_selected)
				ImGui::PushStyleColor(ImGuiCol_Button, ImGui::GetStyleColorVec4(ImGuiCol_ButtonHovered));
			bool pressed = ImGui::Button(label, ImVec2(-1, 0));
			if (idx == s_selected)
				ImGui::PopStyleColor();
			if (ImGui::IsItemHovered())
				s_selected = idx;
			return pressed;
		};

		if (MenuItem("Resume", 0))
			g_ImGuiMenuVisible = false;
		if (MenuItem("Disconnect", 1))
		{
			g_ImGuiMenuVisible = false;
			g_ImGuiCreateServerVisible = false;
			g_ImGuiVisible = false;
			IN_SetVisibleMouse(false);
			IgnoreNextMouseDelta();
			gEngfuncs.pfnClientCmd((char*)"disconnect\n");
		}
		if (MenuItem("Find Servers", 2))
			gEngfuncs.pfnClientCmd((char*)"imgui_servers\n");
		if (MenuItem("Create Server", 3))
			ImGui_CreateServer();
		if (MenuItem("Options", 4))
			gEngfuncs.pfnClientCmd((char*)"imgui_options\n");
		if (MenuItem("Quit", 5))
		{
			g_ImGuiQuitConfirmVisible = true;
			ImGui::OpenPopup("Quit?");
		}

		ImGui::PopStyleVar(2);
		ImGui::EndChild();

		ImGui::SetCursorPos(ImVec2(pad + sideW + pad, pad));
		ImGui::BeginChild("##right", ImVec2(io.DisplaySize.x - (pad * 3.0f + sideW), io.DisplaySize.y - pad * 2.0f - 30.0f), true);
		ImGui::TextUnformatted("QuickMatch");
		ImGui::Separator();
		switch (s_selected)
		{
		case 0: ImGui::TextUnformatted("Return to the game."); break;
		case 1: ImGui::TextUnformatted("Disconnect from the current server."); break;
		case 2: ImGui::TextUnformatted("Browse and join online servers."); break;
		case 3: ImGui::TextUnformatted("Start a local server and select a map."); break;
		case 4: ImGui::TextUnformatted("Configure video/audio/controls."); break;
		case 5: ImGui::TextUnformatted("Exit the game."); break;
		default: break;
		}
		ImGui::EndChild();

		ImGui::SetCursorPos(ImVec2(pad + sideW + pad, io.DisplaySize.y - pad - 22.0f));
		ImGui::TextUnformatted("ImGui UI");

		if (ImGui::BeginPopupModal("Quit?", &g_ImGuiQuitConfirmVisible, ImGuiWindowFlags_AlwaysAutoResize))
		{
			ImGui::TextUnformatted("Are you sure you want to quit?");
			if (ImGui::Button("Yes", ImVec2(120, 0)))
			{
				g_ImGuiMenuVisible = false;
				g_ImGuiCreateServerVisible = false;
				g_ImGuiVisible = false;
				IN_SetVisibleMouse(false);
				IgnoreNextMouseDelta();
				gEngfuncs.pfnClientCmd((char*)"quit\n");
				g_ImGuiQuitConfirmVisible = false;
				ImGui::CloseCurrentPopup();
			}
			ImGui::SameLine();
			if (ImGui::Button("No", ImVec2(120, 0)))
			{
				g_ImGuiQuitConfirmVisible = false;
				ImGui::CloseCurrentPopup();
			}
			ImGui::EndPopup();
		}

		ImGui::End();
	}

	if (g_ImGuiCreateServerVisible)
	{
		ImGui::SetNextWindowSize(ImVec2(380, 260), ImGuiCond_FirstUseEver);
		ImGui::Begin("Create Server", &g_ImGuiCreateServerVisible);

		if (ImGui::BeginTabBar("##createservertabs"))
		{
			if (ImGui::BeginTabItem("Server"))
			{
				g_ImGuiCreateServerTab = 0;
				ImGui::EndTabItem();
			}
			if (ImGui::BeginTabItem("Game"))
			{
				g_ImGuiCreateServerTab = 1;
				ImGui::EndTabItem();
			}
			ImGui::EndTabBar();
		}

		if (g_ImGuiCreateServerTab == 0)
		{
			ImGui::Spacing();
			ImGui::TextUnformatted("Map");
			ImGui::SameLine();
			ImGui::SetNextItemWidth(220.0f);
			if (ImGui::BeginCombo("##map", g_ImGuiCreateServerMaps.empty() ? "<none>" : g_ImGuiCreateServerMaps[g_ImGuiCreateServerSelectedMap].c_str()))
			{
				for (int i = 0; i < (int)g_ImGuiCreateServerMaps.size(); ++i)
				{
					bool selected = (i == g_ImGuiCreateServerSelectedMap);
					if (ImGui::Selectable(g_ImGuiCreateServerMaps[i].c_str(), selected))
						g_ImGuiCreateServerSelectedMap = i;
					if (selected)
						ImGui::SetItemDefaultFocus();
				}
				ImGui::EndCombo();
			}
		}
		else
		{
			ImGui::Spacing();
			ImGui::BeginChild("##game", ImVec2(0, -ImGui::GetFrameHeightWithSpacing()), true);
			ImGui::EndChild();
		}

		ImGui::SetCursorPosY(ImGui::GetWindowHeight() - ImGui::GetFrameHeightWithSpacing() - 10.0f);
		ImGui::SetCursorPosX(ImGui::GetWindowWidth() - 160.0f);
		if (ImGui::Button("Start", ImVec2(70, 0)))
		{
			std::string mapName;
			if (g_ImGuiCreateServerSelectedMap <= 0 && g_ImGuiCreateServerMaps.size() > 1)
			{
				int idx = 1 + (rand() % ((int)g_ImGuiCreateServerMaps.size() - 1));
				mapName = g_ImGuiCreateServerMaps[idx];
			}
			else if (!g_ImGuiCreateServerMaps.empty())
			{
				mapName = g_ImGuiCreateServerMaps[g_ImGuiCreateServerSelectedMap];
			}

			if (!mapName.empty() && mapName[0] != '<')
			{
				g_ImGuiMenuVisible = false;
				g_ImGuiCreateServerVisible = false;
				g_ImGuiVisible = false;
				IN_SetVisibleMouse(false);
				IgnoreNextMouseDelta();
				std::string cmd = "map ";
				cmd += mapName;
				cmd += "\n";
				gEngfuncs.pfnClientCmd((char*)cmd.c_str());
			}
		}
		ImGui::SameLine();
		if (ImGui::Button("Cancel", ImVec2(70, 0)))
		{
			g_ImGuiCreateServerVisible = false;
		}

		ImGui::End();
	}
	
	{
		static bool s_prevAnyVisible = false;
		bool anyVisible = ImGui_IsVisible();
		if (anyVisible != s_prevAnyVisible)
		{
			IN_SetVisibleMouse(anyVisible);
			IgnoreNextMouseDelta();
			s_prevAnyVisible = anyVisible;
		}
	}

	ImGui::Render();
	ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
}

// Input handling
void ImGui_MouseEvent(int mstate)
{
	if (!ImGui_IsVisible())
		return;
		
	ImGuiIO& io = ImGui::GetIO();
	
	// Mouse button states
	io.AddMouseButtonEvent(0, (mstate & 1) != 0);  // Left
	io.AddMouseButtonEvent(1, (mstate & 2) != 0);  // Right
	io.AddMouseButtonEvent(2, (mstate & 4) != 0);  // Middle
}

void ImGui_KeyEvent(int key, int down)
{
	if (!ImGui_IsVisible())
		return;
		
	ImGuiIO& io = ImGui::GetIO();
	
	// Convert key codes
	ImGuiKey imguiKey = ImGuiKey_None;
	
	switch (key)
	{
	case K_TAB: imguiKey = ImGuiKey_Tab; break;
	case K_LEFTARROW: imguiKey = ImGuiKey_LeftArrow; break;
	case K_RIGHTARROW: imguiKey = ImGuiKey_RightArrow; break;
	case K_UPARROW: imguiKey = ImGuiKey_UpArrow; break;
	case K_DOWNARROW: imguiKey = ImGuiKey_DownArrow; break;
	case K_PGUP: imguiKey = ImGuiKey_PageUp; break;
	case K_PGDN: imguiKey = ImGuiKey_PageDown; break;
	case K_HOME: imguiKey = ImGuiKey_Home; break;
	case K_END: imguiKey = ImGuiKey_End; break;
	case K_INS: imguiKey = ImGuiKey_Insert; break;
	case K_DEL: imguiKey = ImGuiKey_Delete; break;
	case K_BACKSPACE: imguiKey = ImGuiKey_Backspace; break;
	case K_SPACE: imguiKey = ImGuiKey_Space; break;
	case K_ENTER: imguiKey = ImGuiKey_Enter; break;
	case K_ESCAPE: imguiKey = ImGuiKey_Escape; break;
	case K_SHIFT: imguiKey = ImGuiKey_LeftShift; break;
	case K_CTRL: imguiKey = ImGuiKey_LeftCtrl; break;
	case K_ALT: imguiKey = ImGuiKey_LeftAlt; break;
	}
	
	if (imguiKey != ImGuiKey_None)
	{
		io.AddKeyEvent(imguiKey, down != 0);
	}
	else if (key >= '0' && key <= '9')
	{
		io.AddKeyEvent(static_cast<ImGuiKey>(ImGuiKey_0 + (key - '0')), down != 0);
	}
}

void ImGui_CharEvent(int charcode)
{
	if (!ImGui_IsVisible())
		return;
		
	ImGuiIO& io = ImGui::GetIO();
	io.AddInputCharacter(charcode);
}

void ImGui_SetMousePos(float x, float y)
{
	// This function is called from input system to update mouse position
	// We don't need to do anything here since ImGui_Frame gets mouse position directly
	// from gEngfuncs.GetMousePosition()
}

#endif
