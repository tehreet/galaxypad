// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "GalaxyPadInput.h"

namespace galaxypad {
class PointerTimeout {
    float x=0, y=0;
    double last=0;
    bool tracking=false;
public:
    bool due(double now, int seconds) const {
        return tracking && seconds>0 && now-last>=seconds;
    }
    bool visible(const InputState& state, double now, int seconds, bool aiming) {
        if (!state.pointerVisible || seconds<=0) {
            tracking=false;
            return state.pointerVisible;
        }
        // Accumulate tiny movements against the last meaningful position so a
        // stationary gyro can settle, but slow deliberate motion wakes the cursor.
        if (!tracking || state.pointerContact || aiming || (state.buttons & (A|B)) ||
            std::abs(state.pointerX-x)>0.002f || std::abs(state.pointerY-y)>0.002f) {
            tracking=true;
            last=now;
            x=state.pointerX;
            y=state.pointerY;
        }
        return !due(now,seconds);
    }
};
}
