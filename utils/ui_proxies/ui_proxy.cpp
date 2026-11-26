#if !defined(_WIN32)
// No-op on non-Windows builds.
int ui_proxy_dummy;
#else

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#ifndef PROXY_DLL_BASENAME
#define PROXY_DLL_BASENAME "vgui"
#endif

static HMODULE s_realModule = NULL;

typedef void* (*CreateInterfaceFn)(const char* pName, int* pReturnCode);

static HMODULE LoadRealModule()
{
	if (s_realModule)
		return s_realModule;

	char dllName[MAX_PATH] = {0};

	// If the user renamed the original DLL to .bak, prefer that.
	wsprintfA(dllName, "%s.dll.bak", PROXY_DLL_BASENAME);
	s_realModule = LoadLibraryA(dllName);
	if (s_realModule)
		return s_realModule;

	// Common alternative names.
	wsprintfA(dllName, "%s_real.dll", PROXY_DLL_BASENAME);
	s_realModule = LoadLibraryA(dllName);
	if (s_realModule)
		return s_realModule;

	wsprintfA(dllName, "%s_orig.dll", PROXY_DLL_BASENAME);
	s_realModule = LoadLibraryA(dllName);
	if (s_realModule)
		return s_realModule;

	return NULL;
}

static CreateInterfaceFn ResolveRealCreateInterface()
{
	HMODULE mod = LoadRealModule();
	if (!mod)
		return NULL;

	FARPROC proc = GetProcAddress(mod, "CreateInterface");
	return reinterpret_cast<CreateInterfaceFn>(proc);
}

extern "C" __declspec(dllexport) void* CreateInterface(const char* pName, int* pReturnCode)
{
	CreateInterfaceFn fn = ResolveRealCreateInterface();
	if (fn)
		return fn(pName, pReturnCode);

	if (pReturnCode)
		*pReturnCode = 1;
	return NULL;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
	(void)hinstDLL;
	(void)fdwReason;
	(void)lpvReserved;
	return TRUE;
}

#endif
