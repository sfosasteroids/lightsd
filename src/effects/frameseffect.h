// SPDX-License-Identifier: GPL-2.0-only
// Pre-made animation from a CSV file: the first row names the columns
// (element id, group or role), then one row per frame at "fps", values 0..1
// (or 0.."scale").
#pragma once

#include "effect.h"

namespace lightsd {

class FramesEffect : public Effect
{
public:
    FramesEffect(const Description &d, const QJsonObject &p);
    bool render(double t, const Context &ctx, Frame &out) const override;

private:
    QVector<ElementList> m_columns;
    QVector<QVector<double>> m_frames;
    double m_fps;
    double m_scale;
};

} // namespace lightsd
