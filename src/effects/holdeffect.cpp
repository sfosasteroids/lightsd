// SPDX-License-Identifier: GPL-2.0-only
#include "holdeffect.h"

namespace lightsd {

HoldEffect::HoldEffect(const Description &d, const QJsonObject &p)
    : Effect(d)
    , m_els(d.resolve(p.value(QStringLiteral("target")).toString(QStringLiteral("all"))))
    , m_level(number(p, "level", 1.0))
{
}

bool HoldEffect::render(double, const Context &, Frame &out) const
{
    for (int i : m_els)
        out.insert(i, m_level);
    return true;
}

} // namespace lightsd
