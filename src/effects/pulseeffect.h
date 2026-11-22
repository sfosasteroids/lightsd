// SPDX-License-Identifier: GPL-2.0-only
// The target fades in and out "count" times, "period" seconds each.
#pragma once

#include "effect.h"

namespace lightsd {

class PulseEffect : public Effect
{
public:
    PulseEffect(const Description &d, const QJsonObject &p);
    bool render(double t, const Context &ctx, Frame &out) const override;

private:
    ElementList m_els;
    int m_count;
    double m_period;
};

} // namespace lightsd
