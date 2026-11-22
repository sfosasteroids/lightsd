// SPDX-License-Identifier: GPL-2.0-only
#include "metereffect.h"

#include <algorithm>
#include <cmath>

namespace lightsd {

MeterEffect::MeterEffect(const Description &d, const QJsonObject &p)
    : Effect(d)
    , m_els(d.resolve(p.value(QStringLiteral("target")).toString(QStringLiteral("meter"))))
    , m_fill(number(p, "fill", 1.2))
    , m_hold(number(p, "hold", 1.0))
{
    const QString mode = p.value(QStringLiteral("mode")).toString(QStringLiteral("loop"));
    m_mode = mode == QLatin1String("static") ? Mode::Static
           : mode == QLatin1String("once")   ? Mode::Once
                                             : Mode::Loop;
}

bool MeterEffect::render(double t, const Context &ctx, Frame &out) const
{
    const double level = std::clamp(ctx.level, 0.0, 1.0);
    if (level >= 0.995) {
        const double v = std::fmod(t, 1.4) < 0.7 ? 1.0 : 0.0;
        for (int i : m_els)
            out.insert(i, v);
        return true;
    }
    if (m_els.size() < 3) {
        for (int i : m_els)
            out.insert(i, std::max(0.15, level));
        return true;
    }

    const int n = m_els.size();
    const double targetLength = std::max(1.0, level * n);
    double progress = 1.0;
    if (m_mode == Mode::Once)
        progress = std::min(1.0, t / m_fill);
    else if (m_mode == Mode::Loop)
        progress = std::min(1.0, std::fmod(t, m_fill + m_hold) / m_fill);

    const double shown = 1.0 + (targetLength - 1.0) * progress;
    for (int k = 0; k < n; ++k)
        out.insert(m_els[k], std::clamp(shown - k, 0.0, 1.0));
    out.insert(m_els[0], 1.0);
    return true;
}

} // namespace lightsd
