// SPDX-License-Identifier: GPL-2.0-only
// Fills a target element by element. "direction": forward, reverse, center
// (from the middle out), edges (from both ends in) or random (a new one per
// chain cycle). "empty": run backwards, lights going off in the reverse of
// the fill order, so a fill followed by an empty goes up and back down.
#pragma once

#include "effect.h"

#include <QStringList>

namespace lightsd {

class FillEffect : public Effect
{
public:
    FillEffect(const Description &d, const QJsonObject &p);
    bool render(double t, const Context &ctx, Frame &out) const override;

private:
    QVector<int> ranks(const QString &direction) const;

    ElementList m_els;
    QVector<double> m_coords;
    double m_mid = 0.0;
    double m_duration;
    bool m_empty;
    QString m_direction;
    QStringList m_choices;
    QHash<QString, QVector<int>> m_ranks;
};

} // namespace lightsd
