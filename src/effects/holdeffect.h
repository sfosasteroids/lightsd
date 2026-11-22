// SPDX-License-Identifier: GPL-2.0-only
// The target at a constant level (typically inside a chain step).
#pragma once

#include "effect.h"

namespace lightsd {

class HoldEffect : public Effect
{
public:
    HoldEffect(const Description &d, const QJsonObject &p);
    bool render(double t, const Context &ctx, Frame &out) const override;

private:
    ElementList m_els;
    double m_level;
};

} // namespace lightsd
