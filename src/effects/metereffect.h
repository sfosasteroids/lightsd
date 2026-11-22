// SPDX-License-Identifier: GPL-2.0-only
// Level meter (charging). The first element always stays lit. Modes:
//   static  the bar shows the level
//   once    it fills up to the level once ("fill" s), then stays
//   loop    it fills ("fill" s), holds ("hold" s) and repeats
// At 100 % the target blinks. With fewer than 3 elements: brightness = level.
#pragma once

#include "effect.h"

namespace lightsd {

class MeterEffect : public Effect
{
public:
    MeterEffect(const Description &d, const QJsonObject &p);
    bool render(double t, const Context &ctx, Frame &out) const override;

private:
    enum class Mode { Static, Once, Loop };
    ElementList m_els;
    double m_fill;
    double m_hold;
    Mode m_mode;
};

} // namespace lightsd
