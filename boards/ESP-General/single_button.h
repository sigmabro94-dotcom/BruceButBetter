#pragma once
#include <stdint.h>

class SingleButtonGesture {
public:
    struct Events {
        bool next = false;
        bool back = false;
        bool select = false;
    };

    static constexpr uint32_t DebounceMs = 25;
    static constexpr uint32_t DoubleClickMs = 350;
    static constexpr uint32_t HoldMs = 1000;

    Events update(bool pressed, uint32_t now) {
        Events events;
        if (pressed != rawPressed) {
            rawPressed = pressed;
            rawChangedAt = now;
        }

        if (pendingClick && !stablePressed && !rawPressed &&
            uint32_t(now - releasedAt) >= DoubleClickMs) {
            pendingClick = false;
            events.next = true;
        }

        if (stablePressed != rawPressed && uint32_t(now - rawChangedAt) >= DebounceMs) {
            stablePressed = rawPressed;
            if (stablePressed) {
                pressedAt = rawChangedAt;
                longPressSent = false;
                doubleClickCandidate = pendingClick &&
                                       uint32_t(rawChangedAt - releasedAt) <= DoubleClickMs;
                if (pendingClick && !doubleClickCandidate) {
                    pendingClick = false;
                    events.next = true;
                }
            } else if (!longPressSent && uint32_t(rawChangedAt - pressedAt) >= HoldMs) {
                if (pendingClick) {
                    pendingClick = false;
                    events.next = true;
                }
                events.select = true;
                longPressSent = true;
            } else if (!longPressSent) {
                if (doubleClickCandidate) {
                    pendingClick = false;
                    events.back = true;
                } else {
                    pendingClick = true;
                    releasedAt = rawChangedAt;
                }
            }
            if (!stablePressed) doubleClickCandidate = false;
        }

        if (stablePressed && rawPressed && !longPressSent &&
            uint32_t(now - pressedAt) >= HoldMs) {
            if (pendingClick) {
                pendingClick = false;
                events.next = true;
            }
            doubleClickCandidate = false;
            longPressSent = true;
            events.select = true;
        }

        return events;
    }

    constexpr bool pressed() const { return stablePressed; }
    constexpr bool idle() const { return !rawPressed && !stablePressed && !pendingClick; }

private:
    bool rawPressed = false;
    bool stablePressed = false;
    bool pendingClick = false;
    bool doubleClickCandidate = false;
    bool longPressSent = false;
    uint32_t rawChangedAt = 0;
    uint32_t pressedAt = 0;
    uint32_t releasedAt = 0;
};
