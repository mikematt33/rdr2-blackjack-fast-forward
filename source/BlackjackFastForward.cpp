#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <winver.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <filesystem>
#include <string_view>
#include <type_traits>
#include <vector>

#include "Playback.h"

__declspec(dllimport) void scriptRegister(HMODULE module, void (*entry)());
__declspec(dllimport) void scriptUnregister(HMODULE module);
__declspec(dllimport) void scriptWait(DWORD milliseconds);
__declspec(dllimport) void nativeInit(UINT64 hash);
__declspec(dllimport) void nativePush64(UINT64 value);
__declspec(dllimport) PUINT64 nativeCall();

using KeyboardHandler = void (*)(DWORD, WORD, BYTE, BOOL, BOOL, BOOL, BOOL);
__declspec(dllimport) void keyboardHandlerRegister(KeyboardHandler handler);
__declspec(dllimport) void keyboardHandlerUnregister(KeyboardHandler handler);

namespace {

using GetStaticPtr = UINT64* (*)(const char*, int);
using Slots = const UINT64*;
using Path = std::filesystem::path;

HMODULE moduleHandle = nullptr;
std::atomic_bool pendingKeys[256]{};
constexpr char scriptName[] = "bjack_sp";
constexpr wchar_t iniName[] = L"BlackjackFastForward.ini";
constexpr wchar_t logName[] = L"BlackjackFastForward.log";

constexpr std::uint32_t Hash(std::string_view name)
{
    std::uint32_t hash = 0;
    for (unsigned char c : name) {
        hash += c;
        hash += hash << 10;
        hash ^= hash >> 6;
    }
    hash += hash << 3;
    hash ^= hash >> 11;
    return hash + (hash << 15);
}

constexpr UINT64 runningThreads = 0x8E34C953364A76DD;
constexpr UINT64 networkInSession = 0xCA97246103B63917;
constexpr UINT64 playerPedId = 0x096275889B8E0EE0;
constexpr UINT64 sceneExists = 0x25557E324489393C;
constexpr UINT64 sceneRunning = 0xCBFC7725DE6CE2E0;
constexpr UINT64 entityPlayingScene = 0x3AB6C7B0BB0DF4B1;
constexpr UINT64 sceneDictionary = 0xAE5ADA4FE3E21ADC;
constexpr UINT64 getSceneRate = 0x43C21623E42B821B;
constexpr UINT64 setSceneRate = 0x75820B801CFF262A;
constexpr UINT64 pauseMenuActive = 0x535384D6067BA42E;
constexpr UINT64 gameTimer = 0x4F67E8ECA7D3F667;
constexpr UINT64 isSpeechPlaying = 0x729072355FA39EC9;
constexpr UINT64 stopSpeech = 0x79D2F0E66F81D90D;
constexpr UINT64 drawRect = 0x405224591DF02025;
constexpr UINT64 varString = 0xFA925AC00EB830B9;
constexpr UINT64 bgSetTextScale = 0xA1253A3C870B6843;
constexpr UINT64 bgSetTextColor = 0x16FA5CE47F184F1E;
constexpr UINT64 bgDisplayText = 0x16794E044C9EFB58;
constexpr UINT64 disableControl = 0xFE99B66D079CF6BC;
constexpr UINT64 drawSprite = 0xC9884ECADE94CB34;
constexpr UINT64 requestTextures = 0xC1BA29DF5631B0F8;
constexpr UINT64 texturesLoaded = 0x54D6900929CCF162;
constexpr UINT64 releaseTextures = 0x4ACA10A91F66F1E2;

// RDR2 1.0.1491.50 bjack_sp.ysc. The first slot in the seat array is its size.
constexpr int rootSlot = 14;
constexpr int playerSeatSlot = rootSlot + 9;
constexpr int tableActorsSlot = rootSlot + 1724;
constexpr int firstSeatPedSlot = tableActorsSlot + 946 + 1;
constexpr int seatStride = 46;
constexpr int dealerSlot = tableActorsSlot + 1239;
constexpr int activeSceneSlot = dealerSlot + 29;
constexpr int presentationPhaseSlot = rootSlot + 1458;
constexpr int presentationStepSlot = rootSlot + 1459;
constexpr int placedBetSlot = rootSlot + 1553;
constexpr int firstPresentationSeatSlot = rootSlot + 17 + 27 + 1;
constexpr int firstNpcWaitSlot = rootSlot + 1711 + 1;
constexpr int blackjackHudSlot = rootSlot + 3218;
constexpr int betPromptSlot = blackjackHudSlot + 253;
constexpr int actionPromptSlot = blackjackHudSlot + 269;
constexpr float maximumSkipRate = 10.0f;

template <typename T>
UINT64 NativeArgument(T value)
{
    if constexpr (std::is_pointer_v<T>) {
        return reinterpret_cast<UINT64>(value);
    } else if constexpr (std::is_same_v<T, float>) {
        return std::bit_cast<std::uint32_t>(value);
    } else {
        return static_cast<UINT64>(value);
    }
}

template <typename Result = std::uint32_t, typename... Args>
Result Native(UINT64 hash, Args... args)
{
    nativeInit(hash);
    (nativePush64(NativeArgument(args)), ...);
    const auto result = nativeCall();
    return result ? static_cast<Result>(*result) : 0;
}

Path ModulePath(HMODULE module)
{
    wchar_t buffer[32768];
    const DWORD length = GetModuleFileNameW(module, buffer, ARRAYSIZE(buffer));
    return length && length < ARRAYSIZE(buffer) ? Path(buffer, buffer + length) : Path();
}

bool IsSupportedBuild(const Path& path)
{
    const DWORD size = GetFileVersionInfoSizeW(path.c_str(), nullptr);
    if (!size) {
        return false;
    }

    std::vector<BYTE> data(size);
    if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data())) {
        return false;
    }

    void* value = nullptr;
    UINT length = 0;
    if (!VerQueryValueW(data.data(), L"\\", &value, &length) ||
        length < sizeof(VS_FIXEDFILEINFO)) {
        return false;
    }

    const auto& version = *static_cast<const VS_FIXEDFILEINFO*>(value);
    return version.dwSignature == 0xFEEF04BD &&
           version.dwFileVersionMS == MAKELONG(0, 1) &&
           version.dwFileVersionLS == MAKELONG(50, 1491);
}

void Log(const Path& path, const char* format, ...)
{
    FILE* file = nullptr;
    if (_wfopen_s(&file, path.c_str(), L"a") != 0) {
        return;
    }

    va_list args;
    va_start(args, format);
    std::vfprintf(file, format, args);
    va_end(args);
    std::fputc('\n', file);
    std::fclose(file);
}

struct Settings {
    bool enabled;
    int initialHalfSteps;
    float skipRate;
    int speedKey;
    int autoSkipKey;
    int menuKey;
    int skipKey;
};

int ReadKey(const Path& path, const wchar_t* name, int fallback)
{
    const auto key = GetPrivateProfileIntW(L"General", name, fallback, path.c_str());
    return key > 0 && key < 255 ? static_cast<int>(key) : fallback;
}

float ReadSpeed(const Path& path, const wchar_t* name, const wchar_t* defaultText,
                float fallback, float minimum, float maximum)
{
    wchar_t speedText[24];
    GetPrivateProfileStringW(L"General", name, defaultText, speedText, ARRAYSIZE(speedText), path.c_str());
    wchar_t* end = nullptr;
    const float speed = std::wcstof(speedText, &end);
    return end != speedText && *end == L'\0' && std::isfinite(speed)
        ? std::clamp(speed, minimum, maximum) : fallback;
}

Settings ReadSettings(const Path& path)
{
    return {
        GetPrivateProfileIntW(L"General", L"Enabled", 1, path.c_str()) != 0,
        static_cast<int>(std::lround(ReadSpeed(path, L"Speed", L"2.0", 2.0f, 1.0f, 4.0f) * 2.0f)),
        ReadSpeed(path, L"SkipSpeed", L"8.0", 8.0f, 4.0f, maximumSkipRate),
        ReadKey(path, L"SpeedKey", VK_F8),
        ReadKey(path, L"AutoSkipKey", VK_F9),
        ReadKey(path, L"MenuKey", VK_F10),
        ReadKey(path, L"SkipKey", VK_TAB),
    };
}

bool KeyDown(int key)
{
    return (GetAsyncKeyState(key) & 0x8000) != 0;
}

void OnKeyboard(DWORD key, WORD, BYTE, BOOL, BOOL alt, BOOL wasDown, BOOL isUp)
{
    if (key < ARRAYSIZE(pendingKeys) && !wasDown && !isUp && !(alt && key == VK_TAB)) {
        pendingKeys[key].store(true, std::memory_order_relaxed);
    }
}

struct Key {
    bool down = true;
    ULONGLONG nextPress = 0;

    bool Poll(int code, ULONGLONG now)
    {
        const bool current = KeyDown(code);
        const bool event = pendingKeys[code].exchange(false, std::memory_order_relaxed);
        const bool pressed = event || (current && !down);
        down = current;
        if (!pressed || now < nextPress) {
            return false;
        }

        // One physical press can arrive through both the message callback and polling.
        nextPress = now + 85;
        return true;
    }
};

struct Keys {
    Key menu, speed, autoSkip, skip, decrease, increase;
    Key up, down, left, right;

    PlaybackInput Poll(const Settings& settings, bool inGame, ULONGLONG now)
    {
        const bool skipPressed = skip.Poll(settings.skipKey, now);
        const PlaybackInput input = {
            menu.Poll(settings.menuKey, now),
            speed.Poll(settings.speedKey, now),
            autoSkip.Poll(settings.autoSkipKey, now),
            skipPressed && !KeyDown(VK_MENU) && !KeyDown(VK_CONTROL),
            static_cast<int>(increase.Poll(VK_OEM_6, now)) - static_cast<int>(decrease.Poll(VK_OEM_4, now)),
            static_cast<int>(down.Poll(VK_DOWN, now)) - static_cast<int>(up.Poll(VK_UP, now)),
            static_cast<int>(right.Poll(VK_RIGHT, now)) - static_cast<int>(left.Poll(VK_LEFT, now)),
        };
        return inGame ? input : PlaybackInput{};
    }
};

bool HasGameFocus()
{
    DWORD owner = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &owner);
    return owner == GetCurrentProcessId();
}

bool ReadSlot(Slots slots, int index, int& out)
{
    const auto address = reinterpret_cast<std::uintptr_t>(slots) + sizeof(UINT64) * index;
    return ReadProcessMemory(GetCurrentProcess(), reinterpret_cast<const void*>(address),
                             &out, sizeof(out), nullptr) != FALSE;
}

bool WriteSlot(Slots slots, int index, int value)
{
    const auto address = reinterpret_cast<std::uintptr_t>(slots) + sizeof(UINT64) * index;
    return WriteProcessMemory(GetCurrentProcess(), reinterpret_cast<void*>(address),
                              &value, sizeof(value), nullptr) != FALSE;
}

struct Table {
    Slots slots = nullptr;
    int playerSeat = -1;
    int dealer = 0;
    int scene = 0;
    int phase = 0;
    int step = 0;
    int betting = 0;
    int choosing = 0;
    int placedBet = 0;

    bool Waiting() const
    {
        // Phase 2 also contains the table's wait after the player submits a bet.
        return !betting && !choosing &&
               ((phase == 2 && placedBet == 1) || (phase >= 3 && phase <= 10));
    }

    bool HasNpcBetCountdowns() const
    {
        // Betting and insurance share a per-seat countdown in bjack_sp.
        return (phase == 2 && step == 5) || (phase == 4 && step == 19);
    }
};

Table ReadTable(GetStaticPtr getStaticPtr)
{
    if (Native(runningThreads, Hash(scriptName)) != 1) {
        return {};
    }

    // V2 provides the thread's stack base at index zero. Read its eight-byte VM slots.
    const Slots slots = getStaticPtr(scriptName, 0);
    int seat = -1;
    int seatedPed = 0;
    if (!slots || !ReadSlot(slots, playerSeatSlot, seat) || seat < 0 || seat >= 4 ||
        !ReadSlot(slots, firstSeatPedSlot + seatStride * seat, seatedPed) ||
        seatedPed <= 0 || static_cast<std::uint32_t>(seatedPed) != Native(playerPedId)) {
        return {};
    }

    Table table;
    table.slots = slots;
    table.playerSeat = seat;
    if (!ReadSlot(slots, dealerSlot, table.dealer) || table.dealer <= 0 ||
        table.dealer == seatedPed || !ReadSlot(slots, activeSceneSlot, table.scene) ||
        !ReadSlot(slots, presentationPhaseSlot, table.phase) ||
        !ReadSlot(slots, presentationStepSlot, table.step) ||
        !ReadSlot(slots, placedBetSlot, table.placedBet) ||
        !ReadSlot(slots, betPromptSlot, table.betting) ||
        !ReadSlot(slots, actionPromptSlot, table.choosing)) {
        return {};
    }

    return table;
}

struct NpcWaits {
    struct Change {
        int originalStart = 0;
        int shortenedStart = 0;
    };

    Slots slots = nullptr;
    int phase = 0;
    int step = 0;
    std::array<Change, 4> changes{};

    static bool IsWaitingNpc(const Table& table, int seat)
    {
        if (seat == table.playerSeat) {
            return false;
        }
        const int actorSlot = firstSeatPedSlot + seatStride * seat;
        int ped = 0, occupied = -1;
        if (!ReadSlot(table.slots, actorSlot, ped) || ped <= 0 ||
            !ReadSlot(table.slots, firstPresentationSeatSlot + 60 * seat, occupied) || occupied == -1) {
            return false;
        }
        if (table.phase == 2) {
            int seatState = 0, pending = 0;
            if (!ReadSlot(table.slots, actorSlot + 6, seatState) ||
                !ReadSlot(table.slots, actorSlot + 37, pending) || (seatState == 3 && pending == 0)) {
                return false;
            }
        }
        return true;
    }

    void Update(const Table& table, float rate, const Path& log)
    {
        if (slots != table.slots || phase != table.phase || step != table.step) {
            changes = {};
            slots = table.slots;
            phase = table.phase;
            step = table.step;
        }
        if (!slots || !table.HasNpcBetCountdowns()) {
            return;
        }

        constexpr float minimumWait = 0.20f;
        const bool shorten = rate > 1.0f && table.Waiting();
        if (!shorten && std::none_of(changes.begin(), changes.end(), [](const Change& change) {
            return change.shortenedStart != 0;
        })) {
            return;
        }
        const float now = shorten ? static_cast<float>(Native<int>(gameTimer)) / 1000.0f : 0.0f;
        for (int seat = 0; seat < static_cast<int>(changes.size()); ++seat) {
            const int clockSlot = firstNpcWaitSlot + 3 * seat;
            auto& change = changes[seat];
            int flags = 0, start = 0;
            if (!IsWaitingNpc(table, seat) ||
                !ReadSlot(slots, clockSlot, flags) || flags != 1 ||
                !ReadSlot(slots, clockSlot + 1, start)) {
                change = {};
                continue;
            }

            if (change.shortenedStart && start == change.shortenedStart) {
                if (!shorten && WriteSlot(slots, clockSlot + 1, change.originalStart)) {
                    change = {};
                }
                continue;
            }
            change = {};
            const float remaining = std::bit_cast<float>(start) - now;
            if (!shorten || !std::isfinite(remaining) || remaining <= minimumWait || remaining > 6.10f) {
                continue;
            }
            const float delay = std::max(minimumWait, remaining / rate);
            const int shortened = std::bit_cast<int>(now + delay);
            if (shortened != start && WriteSlot(slots, clockSlot + 1, shortened)) {
                change = {start, shortened};
                Log(log, "NPC seat %d %s wait %.2fs -> %.2fs.", seat + 1,
                    phase == 2 ? "bet" : "insurance", remaining, delay);
            }
        }
    }
};

float SceneRate(int scene)
{
    return std::bit_cast<float>(Native(getSceneRate, scene));
}

bool NearRate(float a, float b)
{
    return std::fabs(a - b) < 0.01f;
}

struct ActiveScene {
    int handle = 0;
    std::uint32_t dictionary = 0;
    float originalRate = 0.0f;
    float appliedRate = 0.0f;
    float reportedRate = 0.0f;
    float requestedMultiplier = 1.0f;

    float ReportedMultiplier() const
    {
        if (originalRate > 0.0f && std::isfinite(reportedRate) && reportedRate > originalRate) {
            return reportedRate / originalRate;
        }
        return 1.0f;
    }

    void Restore()
    {
        if (handle && appliedRate > 0.0f && !NearRate(originalRate, appliedRate) &&
            Native(sceneExists, handle) && Native(sceneDictionary, handle) == dictionary &&
            NearRate(SceneRate(handle), appliedRate)) {
            Native(setSceneRate, handle, std::bit_cast<std::uint32_t>(originalRate));
        }
        *this = {};
    }

    void Update(const Table& table, float speed, const Path& log)
    {
        const int scene = speed > 1.0f && table.scene > 0 ? table.scene : 0;
        if (scene == handle && (scene == 0 || speed == requestedMultiplier)) {
            return;
        }

        Restore();
        if (!scene || !Native(sceneExists, scene) || !Native(sceneRunning, scene, false) ||
            !Native(entityPlayingScene, table.dealer, scene)) {
            return;
        }

        handle = scene;
        requestedMultiplier = speed;
        // This scene comes from bjack_sp's dealer slot, with the dealer's
        // participation confirmed above. The dictionary hash is for restoration.
        dictionary = Native(sceneDictionary, scene);
        originalRate = SceneRate(scene);
        if (!std::isfinite(originalRate) || originalRate <= 0.0f || originalRate >= maximumSkipRate) {
            Log(log, "Scene %d has an unexpected starting rate %.2f.", scene, originalRate);
            return;
        }

        const float targetRate = std::min(originalRate * speed, maximumSkipRate);
        Native(setSceneRate, scene, std::bit_cast<std::uint32_t>(targetRate));
        reportedRate = SceneRate(scene);
        appliedRate = std::isfinite(reportedRate) && reportedRate > 0.0f ? reportedRate : targetRate;
        Log(log, "Scene %d (%08X) rate %.2f -> %.2f (requested %.2f).",
            scene, dictionary, originalRate, reportedRate, targetRate);
    }
};

struct KeyLabels {
    char autoSkip[24], menu[24], skip[24];
};

template <std::size_t Size>
void KeyLabel(int key, char (&label)[Size])
{
    const UINT scanCode = MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_VSC_EX);
    const LONG extended = (scanCode & 0xFF00) != 0 ? 1L << 24 : 0;
    const LONG keyInfo = (static_cast<LONG>(scanCode & 0xFF) << 16) | extended;
    if (!GetKeyNameTextA(keyInfo, label, static_cast<int>(Size))) {
        std::snprintf(label, Size, "Key %d", key);
    }
}

void Text(float x, float y, const char* text, float scale, int red, int green, int blue)
{
    Native(bgSetTextScale, scale, scale);
    Native(bgSetTextColor, red, green, blue, 255);
    const auto value = Native<UINT64>(varString, 10, "LITERAL_STRING", text);
    if (value) {
        Native(bgDisplayText, value, x, y);
    }
}

enum class SkipEnd { None, YourTurn, NextBet, Stopped };

struct SkipFeedback {
    static constexpr std::uint64_t completionDurationMs = 1100;

    bool active = false;
    float confirmedMultiplier = 1.0f;
    SkipEnd end = SkipEnd::None;
    std::uint64_t endVisibleUntil = 0;

    void Update(const Table& table, bool skipping, float multiplier, std::uint64_t now)
    {
        if (!table.dealer) {
            *this = {};
            return;
        }
        if (skipping) {
            if (!active) {
                *this = {};
            }
            confirmedMultiplier = std::max(confirmedMultiplier, multiplier);
        } else if (active) {
            if (table.Waiting()) {
                end = SkipEnd::Stopped;
            } else {
                end = table.phase == 2 ? SkipEnd::NextBet : SkipEnd::YourTurn;
            }
            endVisibleUntil = now + completionDurationMs;
        }
        active = skipping;
    }

};

constexpr float menuLeft = 0.024f;
constexpr float menuWidth = 0.193f;
constexpr float menuTop = 0.169f;
constexpr float textLeft = menuLeft + 0.009f;

struct Color { int r, g, b, a; };
constexpr Color redHeader{144, 14, 10, 247};
constexpr Color black{8, 7, 6, 246};
constexpr Color body{14, 12, 11, 229};
constexpr Color paper{245, 239, 224, 250};
constexpr Color textWhite{245, 241, 232, 255};
constexpr char menuTextures[] = "menu_textures";

void MenuRect(float top, float height, Color color)
{
    Native(drawRect, menuLeft + menuWidth * 0.5f, top + height * 0.5f, menuWidth, height,
           color.r, color.g, color.b, color.a, false, true);
}

void MenuSprite(const char* sprite, float x, float y, float width, float height, Color color)
{
    Native(drawSprite, menuTextures, sprite, x, y, width, height, 0.0f,
           color.r, color.g, color.b, color.a, false);
}

void DrawFeedback(const SkipFeedback& feedback, const Playback& playback, std::uint64_t now,
                  std::uint64_t autoNoticeUntil)
{
    const float top = playback.menuOpen ? 0.407f : 0.203f;
    char line[48];
    const char* label = nullptr;
    if (now < autoNoticeUntil) {
        label = playback.autoSkipEnabled ? "Auto-skip enabled" : "Auto-skip disabled";
    } else if (feedback.active && feedback.confirmedMultiplier > 1.01f) {
        std::snprintf(line, sizeof(line), "Fast-forward  %.1fx", feedback.confirmedMultiplier);
        label = line;
    } else if (feedback.active) {
        label = "Fast-forward";
    } else if (now < feedback.endVisibleUntil) {
        switch (feedback.end) {
            case SkipEnd::YourTurn: label = "Your turn"; break;
            case SkipEnd::NextBet: label = "Next bet"; break;
            case SkipEnd::Stopped: label = "Fast-forward stopped"; break;
            default: break;
        }
    }
    if (!label) {
        return;
    }

    Native(drawRect, menuLeft + 0.065f, top + 0.013f, 0.130f, 0.026f, 10, 8, 7, 175, false, true);
    Text(menuLeft + 0.006f, top + 0.002f, label, 0.26f, 236, 231, 220);
}

void DrawMenuRow(MenuRow row, float top, const char* label, const char* value,
                 MenuRow selectedRow, bool hasTextures)
{
    const bool selected = selectedRow == row;
    if (selected) {
        MenuRect(top, 0.035f, paper);
    }
    const Color ink = selected ? black : textWhite;
    Text(textLeft, top + 0.007f, label, 0.30f, ink.r, ink.g, ink.b);
    Text(menuLeft + 0.141f, top + 0.007f, value, 0.29f, ink.r, ink.g, ink.b);
    if (selected && hasTextures) {
        MenuSprite("selection_arrow_left", menuLeft + 0.132f, top + 0.0175f, 0.006f, 0.011f, ink);
        MenuSprite("selection_arrow_right", menuLeft + 0.181f, top + 0.0175f, 0.006f, 0.011f, ink);
    }
}

void DrawMenu(const Playback& playback, const KeyLabels& keys, bool hasTextures)
{
    constexpr float rowsTop = menuTop + 0.057f;
    constexpr float footerTop = rowsTop + 3 * 0.035f;
    MenuRect(menuTop, 0.230f, body);
    MenuRect(menuTop, 0.057f, redHeader);
    Text(textLeft + 0.003f, menuTop + 0.010f, "BLACKJACK", 0.46f, 251, 243, 225);

    char speed[24];
    std::snprintf(speed, sizeof(speed), "%.1fx", playback.Speed());
    DrawMenuRow(MenuRow::AutoSkip, rowsTop, "Auto-skip", playback.autoSkipEnabled ? "On" : "Off",
                playback.selected, hasTextures);
    DrawMenuRow(MenuRow::SpeedBoost, rowsTop + 0.035f, "Speed boost", playback.speedEnabled ? "On" : "Off",
                playback.selected, hasTextures);
    DrawMenuRow(MenuRow::PlaybackSpeed, rowsTop + 0.070f, "Playback speed", speed,
                playback.selected, hasTextures);

    MenuRect(footerTop, 0.068f, black);
    if (hasTextures) {
        MenuSprite("divider_line", menuLeft + menuWidth * 0.5f, footerTop + 0.001f,
                   menuWidth - 0.012f, 0.002f, Color{191, 171, 148, 165});
    }
    Text(textLeft, footerTop + 0.007f, "Up / Down  Select", 0.26f, 236, 231, 220);
    Text(textLeft + 0.086f, footerTop + 0.007f, "Left / Right  Change", 0.26f, 236, 231, 220);

    char line[96];
    std::snprintf(line, sizeof(line), "%s Auto-skip     %s Close", keys.autoSkip, keys.menu);
    Text(textLeft, footerTop + 0.036f, line, 0.25f, 182, 174, 161);
}

void DrawKeyHint(float left, const char* key, const char* caption)
{
    const float width = 0.008f + 0.006f * static_cast<float>(std::min(std::string_view(key).size(), std::size_t{8}));
    Native(drawRect, left + width * 0.5f, menuTop + 0.013f, width, 0.023f,
           236, 230, 215, 225, false, true);
    Text(left + 0.004f, menuTop + 0.002f, key, 0.25f, 16, 13, 11);
    Text(left + width + 0.005f, menuTop + 0.002f, caption, 0.27f, 245, 239, 225);
}

void DrawClosedHint(const Playback& playback, const Table& table, const KeyLabels& keys)
{
    Native(drawRect, menuLeft + 0.089f, menuTop + 0.013f, 0.178f, 0.028f, 9, 8, 7, 145, false, true);
    DrawKeyHint(menuLeft + 0.002f, keys.menu, "Blackjack");
    if (playback.autoSkipEnabled) {
        Text(menuLeft + 0.093f, menuTop + 0.002f, "Auto-skip on", 0.24f, 218, 211, 196);
    } else if (table.Waiting()) {
        DrawKeyHint(menuLeft + 0.093f, keys.skip, playback.skipUntil ? "Cancel" : "Skip");
    }
}

void ReserveMenuArrows()
{
    constexpr std::uint32_t betControls[] = {
        Hash("input_minigame_increase_bet"),
        Hash("input_minigame_decrease_bet"),
        Hash("input_minigame_change_bet_axis_y"),
    };
    for (const auto control : betControls) {
        Native(disableControl, 0, control, false);
        Native(disableControl, 2, control, false);
    }
}

void Run()
{
    const Path folder = ModulePath(moduleHandle).parent_path();
    if (folder.empty()) {
        return;
    }
    const Path log = folder / logName;
    FILE* file = nullptr;
    if (_wfopen_s(&file, log.c_str(), L"w") == 0) {
        std::fclose(file);
    }

    if (!IsSupportedBuild(ModulePath(nullptr))) {
        Log(log, "Stopped: this build supports RDR2 1.0.1491.50.");
        return;
    }

    const auto hook = GetModuleHandleW(L"ScriptHookRDR2.dll");
    const auto address = GetProcAddress(hook, "?getStaticPtr@@YAPEA_KPEBDH@Z");
    if (!address) {
        Log(log, "Stopped: ScriptHookRDR2 V2 is required (getStaticPtr missing).");
        return;
    }
    const auto getStaticPtr = std::bit_cast<GetStaticPtr>(address);
    const Settings settings = ReadSettings(folder / iniName);
    if (!settings.enabled) {
        Log(log, "Disabled in the INI.");
        return;
    }

    Log(log, "v0.4.0 ready. Speed and auto-skip start off. Manual skip is available.");
    KeyLabels labels{};
    KeyLabel(settings.autoSkipKey, labels.autoSkip);
    KeyLabel(settings.menuKey, labels.menu);
    KeyLabel(settings.skipKey, labels.skip);
    Keys keys;
    Playback playback;
    playback.halfSteps = settings.initialHalfSteps;
    ActiveScene active;
    NpcWaits npcWaits;
    SkipFeedback feedback;
    bool atTable = false;
    bool menuArtRequested = false;
    ULONGLONG nextSpeechCheck = 0;
    ULONGLONG autoNoticeUntil = 0;
    for (;;) {
        if (Native(networkInSession) || Native(runningThreads, Hash("net_main_online"))) {
            Log(log, "Online session detected. Fast-forward stopped for this session.");
            return;
        }

        const Table table = ReadTable(getStaticPtr);
        const bool seated = table.dealer != 0;
        if (seated != atTable) {
            Log(log, seated ? "Blackjack table detected." : "Left blackjack table.");
            atTable = seated;
            autoNoticeUntil = 0;
        }

        const bool visible = seated && !Native(pauseMenuActive);
        const bool inGame = visible && HasGameFocus();
        const auto now = GetTickCount64();
        const auto input = keys.Poll(settings, inGame, now);
        const bool waiting = table.Waiting();
        const bool autoBefore = playback.autoSkipEnabled;
        playback.Update(input, seated, waiting, now);
        if (autoBefore != playback.autoSkipEnabled) {
            autoNoticeUntil = now + 1400;
            Log(log, "Auto-skip %s via %s.",
                playback.autoSkipEnabled ? "on" : "off", input.autoSkip ? "shortcut" : "menu");
        }
        if (input.speed || input.autoSkip || input.skip || (playback.menuOpen && input.menuChange)) {
            Log(log, "Controls: speed %s, auto-skip %s, manual skip %s (phase %d, prompt %d/%d).",
                playback.speedEnabled ? "on" : "off", playback.autoSkipEnabled ? "on" : "off",
                playback.skipUntil ? "on" : "off", table.phase, table.betting, table.choosing);
        }
        if (inGame && playback.menuOpen && table.betting) {
            ReserveMenuArrows();
        }

        const bool skipping = playback.IsSkipping(waiting);
        if (seated && skipping != feedback.active) {
            Log(log, "Skip %s (auto-skip %s, phase %d, bet placed %d, prompt %d/%d).",
                skipping ? "started" : "ended", playback.autoSkipEnabled ? "on" : "off",
                table.phase, table.placedBet, table.betting, table.choosing);
        }
        if (inGame && skipping && (!feedback.active || now >= nextSpeechCheck)) {
            if (Native(isSpeechPlaying, table.dealer)) {
                Native(stopSpeech, table.dealer, 0);
            }
            nextSpeechCheck = now + 100;
        }
        const float rate = inGame ? playback.Rate(waiting, settings.skipRate) : 1.0f;
        active.Update(table, rate, log);
        npcWaits.Update(table, rate, log);
        feedback.Update(table, skipping, active.ReportedMultiplier(), now);
        const bool drawMenu = visible && playback.menuOpen;
        if (drawMenu != menuArtRequested) {
            if (drawMenu) {
                Native(requestTextures, menuTextures, false);
            } else {
                Native(releaseTextures, menuTextures);
            }
            menuArtRequested = drawMenu;
        }
        if (visible) {
            if (drawMenu) {
                DrawMenu(playback, labels, Native(texturesLoaded, menuTextures) != 0);
            } else {
                DrawClosedHint(playback, table, labels);
            }
            DrawFeedback(feedback, playback, now, autoNoticeUntil);
        }
        scriptWait(seated ? 0 : 100);
    }
}

void ScriptMain()
{
    Run();
    for (;;) {
        scriptWait(1000);
    }
}

} // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID)
{
    if (reason == DLL_PROCESS_ATTACH) {
        moduleHandle = module;
        scriptRegister(module, ScriptMain);
        keyboardHandlerRegister(OnKeyboard);
    } else if (reason == DLL_PROCESS_DETACH) {
        keyboardHandlerUnregister(OnKeyboard);
        scriptUnregister(module);
    }
    return TRUE;
}
