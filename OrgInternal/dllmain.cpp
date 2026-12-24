#include "includes.h"
#include "game/hooking.h"
#include "mem/callstack.h"

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID reserved) {
	SPOOF_FUNC;
	if (reason == DLL_PROCESS_ATTACH) {
		g_module = module;
		sobed::init();
	}
	return TRUE;
}
