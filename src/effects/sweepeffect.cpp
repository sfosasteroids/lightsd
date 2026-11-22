// SPDX-License-Identifier: GPL-2.0-only
#include "sweepeffect.h"

#include <algorithm>
#include <cmath>

namespace lightsd {

SweepEffect::SweepEffect(const Description &d, const QJsonObject &p)
    : Effect(d)
    , m_els(d.resolve(p.value(QStringLiteral("target")).toString(QStringLiteral("all"))))
    , m_period(number(p, "period", 1.2))
    , m_width(number(p, "width", 0.15))
{
    const QString axis = p.value(QStringLiteral("axis")).toString(QStringLiteral("x"));
    const int n = m_els.size();
    for (int k = 0; k < n; ++k) {
        const Element &e = d.elements()[m_els[k]];
        double c = double(k) / std::max(1, n - 1);
        if (axis == QLatin1String("angle") && !std::isnan(e.x) && !std::isnan(e.y))
            c = std::fmod(std::atan2(e.y - 0.5, e.x - 0.5) / (2 * M_PI) + 1.0, 1.0);
        else if (axis == QLatin1String("x") && !std::isnan(e.x))
            c = e.x;
        else if (axis == QLatin1String("y") && !std::isnan(e.y))
            c = e.y;
        m_coords.append(c);
    }
}

bool SweepEffect::render(double t, const Context &, Frame &out) const
{
    const double pos = std::fmod(t, m_period) / m_period * (1 + 2 * m_width) - m_width;
    for (int k = 0; k < m_els.size(); ++k)
        out.insert(m_els[k], std::max(0.0, 1.0 - std::abs(m_coords[k] - pos) / m_width));
    return true;
}

} // namespace lightsd
