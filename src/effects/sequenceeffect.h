// SPDX-License-Identifier: GPL-2.0-only
// Groups light one after another with a triangle fade. A single group is
// pulsed "single_repeat" times instead.
#pragma once

#include "effect.h"

namespace lightsd {

class SequenceEffect : public Effect
{
public:
    SequenceEffect(const Description &d, const QJsonObject &p);
    bool render(double t, const Context &ctx, Frame &out) const override;

private:
    QVector<ElementList> m_groups;
    double m_step;
    double m_gap;
};

} // namespace lightsd
