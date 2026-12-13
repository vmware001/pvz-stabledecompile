#include "LawnApp.h"
#include "Resources.h"
#include "Sexy.TodLib/TodStringFile.h"
#include "GameConstants.h"

using namespace Sexy;

bool (*gAppCloseRequest)();				//[0x69E6A0]
bool (*gAppHasUsedCheatKeys)();			//[0x69E6A4]
SexyString (*gGetCurrentLevelName)();

//0x44E8F0
#include <shlwapi.h> 
static std::string GetExeDirectory() {
	char exePath[MAX_PATH];
	GetModuleFileNameA(NULL, exePath, MAX_PATH); 
	PathRemoveFileSpecA(exePath);

	return std::string(exePath);
}

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nCmdShow)
{
	gHInstance = hInstance;

#if defined(_SHOW_OUTPUT_CONSOLE)
    // 测试用: PVZ_NO_CONSOLE=1 时不创建调试控制台窗口(便于无人值守静默测试, 不弹出任何窗口);
    // 此时 stdout/stderr 保持启动方重定向的句柄, TodTrace/断言文本可以直接写进文件.
    {
        char aNoConsole[8] = {0};
        bool aSuppressConsole = GetEnvironmentVariableA("PVZ_NO_CONSOLE", aNoConsole, sizeof(aNoConsole)) > 0
            && aNoConsole[0] == '1';
        if (!aSuppressConsole)
        {
            AllocConsole();

            FILE* dummy;
            freopen_s(&dummy, "CONIN$", "r", stdin);
            freopen_s(&dummy, "CONOUT$", "w", stdout);
            freopen_s(&dummy, "CONOUT$", "w", stderr);

            HANDLE hInput = GetStdHandle(STD_INPUT_HANDLE);
            DWORD prevMode;
            GetConsoleMode(hInput, &prevMode);

            SetConsoleMode(hInput, (prevMode & ~ENABLE_QUICK_EDIT_MODE) | ENABLE_EXTENDED_FLAGS | ENABLE_INSERT_MODE | ENABLE_PROCESSED_INPUT);
        }
    }
#endif

	TodStringListSetColors(gLawnStringFormats, gLawnStringFormatCount);
	gGetCurrentLevelName = LawnGetCurrentLevelName;
	gAppCloseRequest = LawnGetCloseRequest;
	gAppHasUsedCheatKeys = LawnHasUsedCheatKeys;

	gLawnApp = new LawnApp();
	std::string exeDir = GetExeDirectory();
	if (Sexy::FileExists(exeDir + "\\properties\\resources.xml")) {
		gLawnApp->mChangeDirTo = exeDir;
	}
	else {
		gLawnApp->mChangeDirTo = (!Sexy::FileExists(_S("properties\\resources.xml")) &&
			Sexy::FileExists(_S("..\\properties\\resources.xml"))) ?
			_S("..") : _S(".");
	}
	
	gLawnApp->Init();
	gLawnApp->Start();
	gLawnApp->Shutdown();
	if (gLawnApp)
		delete gLawnApp;

	return 0;
};