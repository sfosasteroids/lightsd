// SPDX-License-Identifier: GPL-2.0-only
#include "randomeffect.h"

#include <cmath>

namespace lightsd {

RandomEffect::RandomEffect(const Description &d, const QJsonObject &p)
    : Effect(d)
    , m_groups(d.resolveGroups(p.value(QStringLiteral("groups")).toString(QStringLiteral("all"))))
    , m_slot(number(p, "slot", 0.12))
    , m_chance(number(p, "chance", 0.5))
{
}

bool RandomEffect::render(double t, const Context &, Frame &out) const
{
    const std::uint64_t slot = std::uint64_t(std::floor(t / m_slot));
    for (int g = 0; g < m_groups.size(); ++g) {
        const double v = unitRandom(slot * 7919 + std::uint64_t(g)) < m_chance ? 1.0 : 0.0;
        for (int i : m_groups[g])
            out.insert(i, v);
    }
    return true;
}

} // namespace lightsd
