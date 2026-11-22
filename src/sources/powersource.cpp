// SPDX-License-Identifier: GPL-2.0-only
#include "powersource.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>

namespace lightsd {

namespace {
const QString Service = QStringLiteral("com.nokia.mce");
const QString RequestPath = QStringLiteral("/com/nokia/mce/request");
const QString RequestIface = QStringLiteral("com.nokia.mce.request");
const QString SignalPath = QStringLiteral("/com/nokia/mce/signal");
const QString SignalIface = QStringLiteral("com.nokia.mce.signal");
} // namespace

PowerSource::PowerSource(QObject *parent)
    : QObject(parent)
{
    QDBusConnection bus = QDBusConnection::systemBus();
    bus.connect(Service, SignalPath, SignalIface, QStringLiteral("charger_state_ind"),
                this, SLOT(onChargerState(QString)));
    bus.connect(Service, SignalPath, SignalIface, QStringLiteral("battery_level_ind"),
                this, SLOT(onBatteryLevel(int)));

    QDBusInterface mce(Service, RequestPath, RequestIface, bus);
    const QDBusReply<QString> state = mce.call(QStringLiteral("get_charger_state"));
    if (state.isValid())
        m_plugged = state.value() == QLatin1String("on");
    const QDBusReply<int> level = mce.call(QStringLiteral("get_battery_level"));
    if (level.isValid())
        m_level = level.value() / 100.0;
}

void PowerSource::onChargerState(const QString &state)
{
    const bool plugged = state == QLatin1String("on");
    if (plugged != m_plugged) {
        m_plugged = plugged;
        Q_EMIT changed();
    }
}

void PowerSource::onBatteryLevel(int percent)
{
    m_level = percent / 100.0;
    Q_EMIT changed();
}

} // namespace lightsd
