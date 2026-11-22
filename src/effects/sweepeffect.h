// SPDX-License-Identifier: GPL-2.0-only
// A soft band moving along an axis: "t" (order), "x", "y" or "angle"
// (around the centre, for matrices). With two elements it alternates.
#pragma once

#include "effect.h"

namespace lightsd {

class SweepEffect : public Effect
{
public:
    SweepEffect(const Description &d, const QJsonObject &p);
    bool render(double t, const Context &ctx, Frame &out) const override;

private:
    ElementList m_els;
    QVector<double> m_coords;
    double m_period;
    double m_width;
};

} // namespace lightsd
