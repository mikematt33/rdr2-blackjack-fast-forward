#pragma once

#include <algorithm>
#include <cstdint>

struct PlaybackInput {
    bool menu = false;
    bool speed = false;
    bool autoSkip = false;
    bool skip = false;
    int speedAdjustment = 0;
    int menuMove = 0;
    int menuChange = 0;
};

enum class MenuRow { AutoSkip, SpeedBoost, PlaybackSpeed, Count };

struct Playback {
    static constexpr std::uint64_t skipTimeoutMs = 30000;
    static constexpr int minimumHalfSteps = 2;
    static constexpr int maximumHalfSteps = 8;

    int halfSteps = 4;
    bool menuOpen = false;
    bool speedEnabled = false;
    bool autoSkipEnabled = false;
    MenuRow selected = MenuRow::AutoSkip;
    std::uint64_t skipUntil = 0;

    float Speed() const { return static_cast<float>(halfSteps) * 0.5f; }

    void SetAutoSkip(bool enabled)
    {
        if (autoSkipEnabled != enabled) {
            autoSkipEnabled = enabled;
            skipUntil = 0;
        }
    }

    void ChangeMenuValue(int direction)
    {
        switch (selected) {
            case MenuRow::AutoSkip: SetAutoSkip(direction > 0); break;
            case MenuRow::SpeedBoost: speedEnabled = direction > 0; break;
            case MenuRow::PlaybackSpeed:
                halfSteps = std::clamp(halfSteps + direction, minimumHalfSteps, maximumHalfSteps);
                break;
            case MenuRow::Count: break;
        }
    }

    void Update(const PlaybackInput& input, bool seated, bool canAdvance, std::uint64_t now)
    {
        if (!seated) {
            menuOpen = false;
        }
        if (!canAdvance || now >= skipUntil) {
            skipUntil = 0;
        }
        if (input.menu) {
            menuOpen = !menuOpen;
        }
        if (input.speed) {
            speedEnabled = !speedEnabled;
        }
        if (input.autoSkip) {
            SetAutoSkip(!autoSkipEnabled);
        }
        if (menuOpen) {
            constexpr int rowCount = static_cast<int>(MenuRow::Count);
            selected = static_cast<MenuRow>((static_cast<int>(selected) + input.menuMove + rowCount) % rowCount);
            if (input.menuChange) {
                ChangeMenuValue(input.menuChange);
            }
            halfSteps = std::clamp(halfSteps + input.speedAdjustment, minimumHalfSteps, maximumHalfSteps);
        }
        if (input.skip && canAdvance && !autoSkipEnabled) {
            skipUntil = skipUntil ? 0 : now + skipTimeoutMs;
        }
    }

    bool IsSkipping(bool canAdvance) const
    {
        return canAdvance && (autoSkipEnabled || skipUntil != 0);
    }

    float Rate(bool canAdvance, float skipRate) const
    {
        if (IsSkipping(canAdvance)) {
            return skipRate;
        }
        return canAdvance && speedEnabled ? Speed() : 1.0f;
    }
};
