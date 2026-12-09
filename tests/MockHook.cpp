#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bit>
#include <cstdio>
#include <cstring>
#include <string_view>

namespace {
using KeyboardHandler = void (*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
KeyboardHandler keyboardHandler = nullptr;
void (*entryPoint)() = nullptr;
HMODULE plugin = nullptr;
UINT64 arguments[12]{};
unsigned argCount = 0;
UINT64 nativeHash = 0;
UINT64 answer = 0;
UINT64 slots[3700]{};
unsigned frame = 0;
unsigned writes = 0;
float rate12 = 1.0f;
float rate30 = 1.0f;
bool isOnline = false;
bool playing = true;
unsigned threadCount = 0;
ULONGLONG ticks = 1000;
int pressedKey = 0;
bool sawClosed = false;
bool sawMenu = false;
bool sawConfirmedRate = false;
unsigned turnBannerFrame = 0;
unsigned autoOnFrame = 0;
unsigned autoOffFrame = 0;
unsigned reservedControls = 0;
unsigned menuTextureRequests = 0;
unsigned menuTextureReleases = 0;
unsigned menuArrows = 0;
bool sawRedHeader = false;
DWORD npcStart = 0;
DWORD playerStart = 0;
DWORD readyNpcStart = 0;
float currentScale = 0.0f;
bool dealerSpeaking = false;
unsigned stops = 0;

[[noreturn]] void Fail(const char* message)
{
    std::fprintf(stderr, "Frame %u: %s\n", frame, message);
    ExitProcess(1);
}

void Check(bool condition, const char* message)
{
    if (!condition) Fail(message);
}

constexpr DWORD Hash(std::string_view text)
{
    DWORD hash = 0;
    for (char character : text) {
        hash += static_cast<unsigned char>(character);
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    return hash + (hash << 15);
}

DWORD StartAfter(float seconds)
{
    return std::bit_cast<DWORD>(static_cast<float>(ticks) / 1000.0f + seconds);
}

bool NpcWaitIsShort()
{
    const auto value = std::bit_cast<float>(static_cast<DWORD>(slots[1727]));
    const float remaining = value - static_cast<float>(ticks) / 1000.0f;
    return remaining > 0.0f && remaining < 1.6f;
}
}

extern "C" __declspec(dllexport) SHORT MockKeyState(int key)
{
    return key == pressedKey ? static_cast<SHORT>(0x8000) : 0;
}

extern "C" __declspec(dllexport) ULONGLONG MockTicks()
{
    return ticks;
}

__declspec(dllexport) void keyboardHandlerRegister(KeyboardHandler handler)
{
    keyboardHandler = handler;
}

__declspec(dllexport) void keyboardHandlerUnregister(KeyboardHandler handler)
{
    Check(handler == keyboardHandler, "ScriptHook unregister keyboard mismatch");
}

__declspec(dllexport) void scriptRegister(HMODULE module, void (*entry)())
{
    plugin = module;
    entryPoint = entry;
}

__declspec(dllexport) void scriptUnregister(HMODULE module)
{
    Check(module == plugin, "ScriptHook unregister module mismatch");
}

__declspec(dllexport) UINT64* getStaticPtr(const char* script, int index)
{
    Check(std::strcmp(script, "bjack_sp") == 0 && index == 0, "incorrect stack access");
    return slots;
}

__declspec(dllexport) void nativeInit(UINT64 hash)
{
    nativeHash = hash;
    argCount = 0;
}

__declspec(dllexport) void nativePush64(UINT64 value)
{
    Check(argCount < ARRAYSIZE(arguments), "too many native args");
    arguments[argCount++] = value;
}

__declspec(dllexport) PUINT64 nativeCall()
{
    answer = 0;
    switch (nativeHash) {
    case 0x535384D6067BA42E:
        break;
    case 0x4F67E8ECA7D3F667:
        Check(slots[3485] == 0 && slots[3501] == 0, "shortened an NPC wait during a player prompt");
        answer = static_cast<DWORD>(ticks);
        break;
    case 0x405224591DF02025:
        Check(argCount == 10, "unexpected drawRect args");
        Check(std::bit_cast<float>(static_cast<DWORD>(arguments[0])) +
              std::bit_cast<float>(static_cast<DWORD>(arguments[2])) * 0.5f <= 0.218f,
              "menu or hint covers the middle of the table");
        sawRedHeader |= arguments[4] == 144 && arguments[5] == 14 && arguments[6] == 10;
        break;
    case 0xC1BA29DF5631B0F8:
        Check(argCount == 2 && std::strcmp(reinterpret_cast<const char*>(arguments[0]), "menu_textures") == 0,
              "wrong native menu texture dictionary");
        ++menuTextureRequests;
        break;
    case 0x54D6900929CCF162:
        Check(argCount == 1 && menuTextureRequests == 1, "used a texture before requesting it");
        answer = frame > 2;
        break;
    case 0xC9884ECADE94CB34:
        Check(argCount == 12, "unexpected drawSprite args");
        Check(std::bit_cast<float>(static_cast<DWORD>(arguments[2])) +
              std::bit_cast<float>(static_cast<DWORD>(arguments[4])) * 0.5f <= 0.218f,
              "sprite covers the middle of the table");
        if (std::strstr(reinterpret_cast<const char*>(arguments[1]), "selection_arrow")) ++menuArrows;
        break;
    case 0x4ACA10A91F66F1E2:
        Check(argCount == 1 && menuTextureRequests == 1, "released an unowned HUD resource");
        ++menuTextureReleases;
        break;
    case 0xFE99B66D079CF6BC:
        Check(argCount == 3 && (arguments[0] == 0 || arguments[0] == 2) && slots[3485] == 1,
              "reserved controls outside betting");
        ++reservedControls;
        break;
    case 0xA1253A3C870B6843:
        Check(argCount == 2 && arguments[0] == arguments[1], "unexpected text scale args");
        currentScale = std::bit_cast<float>(static_cast<DWORD>(arguments[0]));
        Check(currentScale >= 0.24f && currentScale <= 0.47f, "text size outside compact HUD range");
        break;
    case 0x16FA5CE47F184F1E:
        Check(argCount == 4, "unexpected text color args");
        break;
    case 0xFA925AC00EB830B9: {
        Check(argCount == 3 && arguments[0] == 10, "unexpected varString args");
        const char* text = reinterpret_cast<const char*>(arguments[2]);
        Check(currentScale > 0.0f, "did not set text scale before drawing");
        Check(!std::strchr(text, '<') && !std::strstr(text, "TEXTFORMAT") &&
              !std::strstr(text, "FONT FACE"), "HUD string still contains raw formatting tags");
        sawClosed |= std::strstr(text, "Blackjack") != nullptr;
        sawMenu |= std::strcmp(text, "Left / Right  Change") == 0;
        sawConfirmedRate |= std::strcmp(text, "Fast-forward  8.0x") == 0;
        if (std::strcmp(text, "Your turn") == 0) turnBannerFrame = frame;
        if (std::strcmp(text, "Auto-skip enabled") == 0) autoOnFrame = frame;
        if (std::strcmp(text, "Auto-skip disabled") == 0) autoOffFrame = frame;
        answer = 0x1020304050607080ULL;
        break;
    }
    case 0x16794E044C9EFB58:
        Check(argCount == 3 && arguments[0] == 0x1020304050607080ULL, "HUD text handle was truncated");
        currentScale = 0.0f;
        break;
    case 0x729072355FA39EC9:
        Check(argCount == 1 && arguments[0] == 57, "unexpected speech target");
        answer = dealerSpeaking;
        break;
    case 0x79D2F0E66F81D90D:
        Check(argCount == 2 && arguments[0] == 57, "stopped the wrong actor");
        dealerSpeaking = false;
        ++stops;
        break;
    case 0xCA97246103B63917:
        Check(argCount == 0, "unexpected network native args");
        answer = isOnline;
        break;
    case 0x8E34C953364A76DD:
        Check(argCount == 1, "unexpected script native args");
        if (arguments[0] == Hash("bjack_sp")) answer = threadCount;
        else Check(arguments[0] == Hash("net_main_online"), "unexpected script hash");
        break;
    case 0x096275889B8E0EE0:
        Check(argCount == 0, "unexpected player native args");
        answer = 10;
        break;
    case 0x25557E324489393C:
        Check(argCount == 1, "unexpected sceneExists native args");
        answer = arguments[0] == 12 || arguments[0] == 20 || arguments[0] == 30;
        break;
    case 0xCBFC7725DE6CE2E0:
        Check(argCount == 2 && arguments[1] == 0, "unexpected sceneRunning native args");
        answer = 1;
        break;
    case 0x3AB6C7B0BB0DF4B1:
        Check(argCount == 2 && arguments[0] == 57, "unexpected dealer");
        answer = playing;
        break;
    case 0xAE5ADA4FE3E21ADC:
        Check(argCount == 1, "unexpected scene dictionary native args");
        answer = arguments[0] == 12 ? 0x262297DCu : 0x7C705012u;
        break;
    case 0x43C21623E42B821B:
        Check(argCount == 1 && (arguments[0] == 12 || arguments[0] == 30), "read unrelated scene rate");
        answer = std::bit_cast<DWORD>(arguments[0] == 12 ? rate12 : rate30);
        break;
    case 0x75820B801CFF262A:
        Check(argCount == 2 && !isOnline, "unexpected rate write");
        Check(arguments[0] == 12 || arguments[0] == 30, "changed unrelated scene");
        (arguments[0] == 12 ? rate12 : rate30) = std::bit_cast<float>(static_cast<DWORD>(arguments[1]));
        ++writes;
        break;
    default:
        Fail("unexpected game native");
    }
    return &answer;
}

__declspec(dllexport) void scriptWait(DWORD milliseconds)
{
    ticks += frame == 6 ? 16 : 120;
    switch (frame++) {
    case 0:
        Check(writes == 0 && milliseconds == 100, "worked outside blackjack");
        slots[23] = 1;
        slots[2731] = 10;
        slots[2977] = 57;
        slots[3006] = 12;
        slots[1472] = 3;
        threadCount = 1;
        break;
    case 1:
        Check(writes == 0 && milliseconds == 0 && sawClosed, "default speed or auto-skip active");
        pressedKey = VK_F10;
        break;
    case 2:
        Check(sawMenu && sawRedHeader && menuTextureRequests == 1 && menuArrows == 0,
              "menu did not draw or lacked texture-loading fallback");
        pressedKey = VK_TAB;
        dealerSpeaking = true;
        break;
    case 3:
        Check(writes == 1 && rate12 == 8.0f && sawConfirmedRate && stops == 1 && menuArrows == 2,
              "manual skip did not accelerate a live dictionary or cut dealer speech");
        slots[3501] = 1;
        break;
    case 4:
        Check(writes == 2 && rate12 == 1.0f, "manual skip did not stop at player action");
        Check(turnBannerFrame == 4, "did not show skip completion at player action");
        pressedKey = 0;
        slots[3501] = 0;
        break;
    case 5:
        Check(writes == 2, "manual skip resumed after player action");
        Check(turnBannerFrame == 5, "skip completion banner did not persist across frames");
        Check(keyboardHandler != nullptr, "ScriptHook keyboard callback not registered");
        pressedKey = VK_MENU;
        keyboardHandler(VK_F9, 1, 0, FALSE, TRUE, FALSE, FALSE);
        break;
    case 6:
        Check(writes == 3 && rate12 == 8.0f && autoOnFrame == 6, "callback F9 did not enable auto-skip with the camera modifier");
        pressedKey = VK_F9;
        break;
    case 7:
        Check(writes == 3 && rate12 == 8.0f, "a polled echo of F9 disabled auto-skip");
        pressedKey = 0;
        slots[1472] = 2;
        slots[1473] = 5;
        slots[3485] = 1;
        slots[2685] = 56;
        slots[2777] = 58;
        slots[2783] = 3;
        npcStart = StartAfter(4.0f);
        playerStart = StartAfter(4.5f);
        readyNpcStart = StartAfter(4.75f);
        slots[1726] = 1;
        slots[1727] = npcStart;
        slots[1729] = 1;
        slots[1730] = playerStart;
        slots[1732] = 1;
        slots[1733] = readyNpcStart;
        break;
    case 8:
        Check(writes == 4 && rate12 == 1.0f, "auto-skip did not stop at betting");
        Check(reservedControls == 6, "menu arrows were not reserved during betting");
        Check(slots[1727] == npcStart, "changed the countdown before the player's bet was accepted");
        slots[3485] = 0;
        slots[1567] = 1;
        slots[3006] = 30;
        playing = false;
        break;
    case 9:
        Check(writes == 4, "changed a scene the dealer was not playing");
        Check(NpcWaitIsShort() && slots[1730] == playerStart && slots[1733] == readyNpcStart,
              "did not shorten the waiting NPC bet without changing player or ready NPC clocks");
        playing = true;
        break;
    case 10:
        Check(writes == 5 && rate30 == 8.0f, "auto-skip did not resume once the bet was accepted");
        pressedKey = VK_LEFT;
        break;
    case 11:
        Check(writes == 6 && rate30 == 1.0f && autoOffFrame == 11, "left arrow did not disable Auto-skip in the menu");
        Check(slots[1727] == npcStart, "disabling auto-skip did not restore the pending bet timer");
        pressedKey = VK_RIGHT;
        slots[1472] = 7;
        slots[3501] = 1;
        break;
    case 12:
        Check(writes == 6 && autoOnFrame == 12, "right arrow did not enable Auto-skip or it accelerated a player choice");
        pressedKey = VK_F9;
        slots[3501] = 0;
        break;
    case 13:
        Check(writes == 6 && autoOffFrame == 13, "F9 polling fallback did not disable auto-skip");
        pressedKey = VK_F8;
        break;
    case 14:
        Check(writes == 7 && rate30 == 2.0f, "F8 did not enable 2x");
        pressedKey = VK_DOWN;
        break;
    case 15:
        pressedKey = 0;
        break;
    case 16:
        pressedKey = VK_DOWN;
        break;
    case 17:
        pressedKey = VK_RIGHT;
        break;
    case 18:
        Check(writes == 9 && rate30 == 2.5f, "menu arrow navigation did not select and change Playback speed");
        slots[1472] = 4;
        slots[1473] = 19;
        slots[3485] = 1;
        slots[1732] = 0;
        npcStart = StartAfter(2.9f);
        slots[1727] = npcStart;
        pressedKey = 0;
        break;
    case 19:
        Check(writes == 10 && rate30 == 1.0f && slots[1727] == npcStart,
              "changed an NPC insurance clock while the player's decision was open");
        slots[3485] = 0;
        break;
    case 20:
        Check(writes == 11 && NpcWaitIsShort() && slots[1730] == playerStart,
              "regular speed did not shorten NPC insurance after the user's choice");
        rate30 = 1.25f;
        slots[2731] = 11;
        break;
    case 21:
        Check(writes == 11 && rate30 == 1.25f && milliseconds == 100 && menuTextureReleases == 1,
              "overwrote another rate or stayed active while unseated");
        slots[2731] = 10;
        threadCount = 2;
        break;
    case 22:
        Check(writes == 11 && milliseconds == 100, "worked on ambiguous blackjack script");
        isOnline = true;
        break;
    case 23:
        Check(writes == 11 && milliseconds == 1000, "did not stop for the online session");
        std::puts("PASS: native-style left HUD, F9 and menu inputs, NPC bet and insurance waits, player prompt guards, and restoration");
        ExitProcess(0);
    default:
        Fail("too many frames");
    }
}

extern "C" __declspec(dllexport) void CheckPlugin()
{
    Check(entryPoint != nullptr, "plugin did not register");
    entryPoint();
    Fail("unexpected script return");
}
