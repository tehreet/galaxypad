// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cmath>
namespace galaxypad {
enum class MenuStep { None, Up, Down, Enter, Back, Right, Close };

// All input must return to neutral after opening, reconnecting or resuming.
// Only vertical movement repeats. Stick hysteresis filters drift around the threshold.
class MenuInput {
    bool armed = false;
    MenuStep held = MenuStep::None;
    double repeatAt = 0;
public:
    MenuStep read(float x, float y, bool a, bool b, bool menu, double now) {
        using S = MenuStep;
        const bool vertical = std::abs(y) >= std::abs(x);
        const float v = vertical ? y : x;
        S step = menu ? S::Close : b ? S::Back : a ? S::Enter : S::None;
        if (step == S::None) {
            if (std::abs(v) < 0.32f) { armed=true; held=S::None; return S::None; }
            if (std::abs(v) < 0.60f) return S::None;
            step = vertical ? (v > 0 ? S::Up : S::Down) : (v > 0 ? S::Right : S::Back);
        }
        if (!armed) return S::None;
        if (step == held) {
            if ((step != S::Up && step != S::Down) || now < repeatAt) return S::None;
            repeatAt = now + 0.115;
        } else {
            repeatAt = now + 0.38;
            held = step;
            if (step != S::Up && step != S::Down) armed=false;
        }
        return step;
    }
};
}
