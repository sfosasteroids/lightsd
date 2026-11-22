// SPDX-License-Identifier: GPL-2.0-only
#include "chaineffect.h"

#include <QJsonArray>

#include <cmath>

namespace lightsd {

ChainEffect::ChainEffect(const Description &d, const QJsonObject &p)
    : Effect(d)
    , m_loop(p.value(QStringLiteral("loop")).toBool())
{
    for (const QJsonValue &v : p.value(QStringLiteral("steps")).toArray()) {
        Step step;
        step.effect = Effect::create(d, v);
        if (!step.effect)
            continue;
        step.duration = v.toObject().value(QStringLiteral("duration")).toDouble(-1.0);
        if (step.duration > 0)
            m_total += step.duration;
        m_steps.push_back(std::move(step));
    }
}

bool ChainEffect::render(double t, const Context &ctx, Frame &out) const
{
    Context local = ctx;
    if (m_loop && m_total > 0) {
        local.cycle = int(std::floor(t / m_total));
        t = std::fmod(t, m_total);
    }
    for (const Step &step : m_steps) {
        if (step.duration < 0 || t < step.duration)
            return step.effect->render(t, local, out);
        t -= step.duration;
    }
    return false;
}

} // namespace lightsd
