// SPDX-License-Identifier: GPL-2.0-only
#include "settings.h"

#include <MGConfItem>

#include <QJsonArray>

#include <algorithm>

namespace lightsd {

Settings::Settings(const Description &d, QObject *parent)
    : QObject(parent)
    , m_d(d)
{
    const QString root = QLatin1String(Root);
    m_brightness = watch(root + QStringLiteral("/brightness"));
    for (const QString &event : d.events().keys()) {
        m_enabled.insert(event, watch(QStringLiteral("%1/%2/enabled").arg(root, event)));
        m_effect.insert(event, watch(QStringLiteral("%1/%2/effect").arg(root, event)));
    }
}

MGConfItem *Settings::watch(const QString &key)
{
    auto *item = new MGConfItem(key, this);
    connect(item, &MGConfItem::valueChanged, this, &Settings::changed);
    return item;
}

double Settings::brightness() const
{
    const int fallback = m_d.defaults().value(QStringLiteral("brightness")).toInt(60);
    return std::clamp(m_brightness->value(fallback).toInt(), 10, 255) / 255.0;
}

bool Settings::enabled(const QString &event) const
{
    const QJsonObject spec = m_d.events().value(event).toObject();
    if (spec.isEmpty())
        return false;
    if (spec.value(QStringLiteral("mandatory")).toBool())
        return true;
    const QVariant v = m_enabled.value(event)->value();
    return v.isValid() ? v.toBool() : spec.value(QStringLiteral("default")).toBool(true);
}

QString Settings::effect(const QString &event) const
{
    const QString fallback = m_d.events().value(event).toObject().value(QStringLiteral("effect")).toString();
    MGConfItem *item = m_effect.value(event);
    const QString chosen = item ? item->value().toString() : QString();
    // Only accept an effect the description offers for this event.
    const QJsonArray offered = m_d.offer().value(event).toArray();
    if (!chosen.isEmpty() && m_d.effects().contains(chosen) && offered.contains(QJsonValue(chosen)))
        return chosen;
    return fallback;
}

} // namespace lightsd
