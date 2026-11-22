// SPDX-License-Identifier: GPL-2.0-only
#include "keepalive.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>

namespace lightsd {

namespace {
const QString Context = QStringLiteral("lightsd");

QDBusInterface mce()
{
    return QDBusInterface(QStringLiteral("com.nokia.mce"), QStringLiteral("/com/nokia/mce/request"),
                          QStringLiteral("com.nokia.mce.request"), QDBusConnection::systemBus());
}
} // namespace

KeepAlive::KeepAlive(QObject *parent)
    : QObject(parent)
{
    connect(&m_timer, &QTimer::timeout, this, &KeepAlive::renew);
}

KeepAlive::~KeepAlive()
{
    setActive(false);
}

void KeepAlive::setActive(bool active)
{
    if (active == m_active)
        return;
    m_active = active;
    if (active) {
        QDBusInterface iface = mce();
        const QDBusReply<int> period = iface.call(QStringLiteral("req_cpu_keepalive_period"), Context);
        const int seconds = period.isValid() && period.value() > 0 ? period.value() : 60;
        m_timer.start(seconds * 750);   // renew well before the period ends
        renew();
    } else {
        m_timer.stop();
        call("req_cpu_keepalive_stop");
    }
}

void KeepAlive::renew()
{
    call("req_cpu_keepalive_start");
}

void KeepAlive::call(const char *method)
{
    QDBusInterface iface = mce();
    iface.asyncCall(QLatin1String(method), Context);
}

} // namespace lightsd
