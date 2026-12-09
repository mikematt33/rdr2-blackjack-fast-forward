#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>

int main()
{
    const auto module = LoadLibraryW(L"BlackjackFastForward.asi");
    if (!module) {
        std::fprintf(stderr, "Failed to load ASI: %lu\n", GetLastError());
        return 1;
    }

    const auto hook = GetModuleHandleW(L"ScriptHookRDR2.dll");
    const auto run = reinterpret_cast<void(*)()>(GetProcAddress(hook, "CheckPlugin"));
    if (!run) {
        std::fputs("Failed to find mock checks.\n", stderr);
        return 1;
    }
    run();
    return 1;
}
