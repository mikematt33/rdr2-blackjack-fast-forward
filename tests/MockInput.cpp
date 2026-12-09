#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bit>

SHORT FixtureKeyState(int key)
{
    const auto hook = GetModuleHandleW(L"ScriptHookRDR2.dll");
    const auto keyboard = std::bit_cast<SHORT (*)(int)>(GetProcAddress(hook, "MockKeyState"));
    return keyboard(key);
}

DWORD FixtureFocus(HWND, LPDWORD process)
{
    *process = GetCurrentProcessId();
    return 1;
}

ULONGLONG FixtureTicks()
{
    const auto hook = GetModuleHandleW(L"ScriptHookRDR2.dll");
    const auto timer = std::bit_cast<ULONGLONG (*)()>(GetProcAddress(hook, "MockTicks"));
    return timer();
}

#define GetAsyncKeyState FixtureKeyState
#define GetWindowThreadProcessId FixtureFocus
#define GetTickCount64 FixtureTicks
#include "../source/BlackjackFastForward.cpp"
