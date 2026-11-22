// SPDX-License-Identifier: GPL-2.0-only
// Groups flicker at random; a new draw every "slot" seconds.
#pragma once

#include "effect.h"

namespace lightsd {

class RandomEffect : public Effect
{
public:
    RandomEffect(const Description &d, const QJsonObject &p);
    bool render(double t, const Context &ctx, Frame &out) const override;

private:
    QVector<ElementList> m_groups;
    double m_slot;
    double m_chance;
};

} // namespace lightsd
