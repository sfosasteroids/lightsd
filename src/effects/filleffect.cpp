// SPDX-License-Identifier: GPL-2.0-only
#include "filleffect.h"

#include <QJsonArray>

#include <algorithm>
#include <cmath>
#include <numeric>

namespace lightsd {

namespace {
const QStringList Directions = {
    QStringLiteral("forward"), QStringLiteral("reverse"), QStringLiteral("center"), QStringLiteral("edges")};
}

FillEffect::FillEffect(const Description &d, const QJsonObject &p)
    : Effect(d)
    , m_els(d.resolve(p.value(QStringLiteral("target")).toString(QStringLiteral("all"))))
    , m_duration(number(p, "duration", 0.6))
    , m_empty(p.value(QStringLiteral("empty")).toBool())
    , m_direction(p.value(QStringLiteral("direction")).toString(QStringLiteral("forward")))
{
    for (int i : m_els)
        m_coords.append(coordinate(d.elements()[i]));
    if (!m_coords.isEmpty()) {
        const auto [lo, hi] = std::minmax_element(m_coords.begin(), m_coords.end());
        m_mid = (*lo + *hi) / 2;
    }
    for (const QString &dir : Directions)
        m_ranks.insert(dir, ranks(dir));

    for (const QJsonValue &v : p.value(QStringLiteral("directions")).toArray())
        if (Directions.contains(v.toString()))
            m_choices.append(v.toString());
    if (m_choices.isEmpty())
        m_choices = Directions;
}

// Position of each element in the fill order for one direction.
QVector<int> FillEffect::ranks(const QString &direction) const
{
    const int n = m_els.size();
    QVector<int> order(n);
    std::iota(order.begin(), order.end(), 0);
    if (direction == QLatin1String("reverse")) {
        std::reverse(order.begin(), order.end());
    } else if (direction == QLatin1String("center")) {
        std::stable_sort(order.begin(), order.end(), [this](int a, int b) {
            return std::abs(m_coords[a] - m_mid) < std::abs(m_coords[b] - m_mid);
        });
    } else if (direction == QLatin1String("edges")) {
        std::stable_sort(order.begin(), order.end(), [this](int a, int b) {
            return std::abs(m_coords[a] - m_mid) > std::abs(m_coords[b] - m_mid);
        });
    }
    QVector<int> rank(n);
    for (int pos = 0; pos < n; ++pos)
        rank[order[pos]] = pos;
    return rank;
}

bool FillEffect::render(double t, const Context &ctx, Frame &out) const
{
    QString direction = m_direction;
    if (direction == QLatin1String("random")) {
        const double r = unitRandom(std::uint64_t(ctx.cycle) * 104729 + 17);
        direction = m_choices.at(std::min(int(r * m_choices.size()), int(m_choices.size()) - 1));
    }
    const QVector<int> rank = m_ranks.value(direction, m_ranks.value(QStringLiteral("forward")));
    const double fraction = std::min(1.0, t / m_duration);
    const double level = (m_empty ? 1.0 - fraction : fraction) * m_els.size();
    for (int k = 0; k < m_els.size(); ++k)
        out.insert(m_els[k], std::clamp(level - rank[k], 0.0, 1.0));
    return true;
}

} // namespace lightsd
