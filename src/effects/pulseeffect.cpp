// SPDX-License-Identifier: GPL-2.0-only
#include "pulseeffect.h"

#include <cmath>

namespace lightsd {

PulseEffect::PulseEffect(const Description &d, const QJsonObject &p)
    : Effect(d)
    , m_els(d.resolve(p.value(QStringLiteral("target")).toString(QStringLiteral("all"))))
    , m_count(p.value(QStringLiteral("count")).toInt(2))
    , m_period(number(p, "period", 0.5))
{
}

bool PulseEffect::render(double t, const Context &, Frame &out) const
{
    if (t >= m_count * m_period)
        return false;
    const double v = triangle(std::fmod(t, m_period) / m_period);
    for (int i : m_els)
        out.insert(i, v);
    return true;
}

} // namespace lightsd
