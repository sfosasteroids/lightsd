// SPDX-License-Identifier: GPL-2.0-only
#include "sequenceeffect.h"

#include <cmath>

namespace lightsd {

SequenceEffect::SequenceEffect(const Description &d, const QJsonObject &p)
    : Effect(d)
    , m_groups(d.resolveGroups(p.value(QStringLiteral("groups")).toString(QStringLiteral("notification"))))
    , m_step(number(p, "step", 0.25))
    , m_gap(number(p, "gap", 0.05))
{
    if (m_groups.size() == 1) {
        const ElementList only = m_groups.first();
        const int repeat = p.value(QStringLiteral("single_repeat")).toInt(3);
        for (int k = 1; k < repeat; ++k)
            m_groups.append(only);
    }
}

bool SequenceEffect::render(double t, const Context &, Frame &out) const
{
    const double period = m_step + m_gap;
    const int slot = int(std::floor(t / period));
    if (slot >= m_groups.size())
        return false;
    const double phase = std::fmod(t, period);
    const double v = phase < m_step ? triangle(phase / m_step) : 0.0;
    for (int i : m_groups[slot])
        out.insert(i, v);
    return true;
}

} // namespace lightsd
