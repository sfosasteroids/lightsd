// SPDX-License-Identifier: GPL-2.0-only
#include "callsource.h"

#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>
#include <QDBusServiceWatcher>
#include <QDBusVariant>
#include <QStringList>

namespace lightsd {

namespace {
const QString Service = QStringLiteral("org.nemomobile.voicecall");
const QString ManagerIface = QStringLiteral("org.nemomobile.voicecall.VoiceCallManager");
const QString CallIface = QStringLiteral("org.nemomobile.voicecall.VoiceCall");
const QString PropertiesIface = QStringLiteral("org.freedesktop.DBus.Properties");

// voicecall's VoiceCallStatus: 5 incoming, 6 waiting.
bool isRinging(const QVariantMap &call)
{
    const QString text = call.value(QStringLiteral("statusText")).toString();
    if (!text.isEmpty())
        return text == QLatin1String("incoming") || text == QLatin1String("waiting");
    const int status = call.value(QStringLiteral("status")).toInt();
    return status == 5 || status == 6;
}
} // namespace

CallSource::CallSource(QObject *parent)
    : QObject(parent)
    , m_watcher(new QDBusServiceWatcher(Service, QDBusConnection::sessionBus(),
                                        QDBusServiceWatcher::WatchForOwnerChange, this))
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(Service, QStringLiteral("/"), ManagerIface, QStringLiteral("voiceCallsChanged"),
                this, SLOT(refresh()));
    connect(m_watcher, &QDBusServiceWatcher::serviceOwnerChanged, this, [this]() {
        m_watched.clear();
        refresh();
    });
    refresh();
}

void CallSource::watchCall(const QString &path)
{
    if (m_watched.contains(path))
        return;
    m_watched.insert(path);
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.connect(Service, path, CallIface, QStringLiteral("statusChanged"), this, SLOT(refresh()));
    bus.connect(Service, path, PropertiesIface, QStringLiteral("PropertiesChanged"), this, SLOT(refresh()));
}

void CallSource::refresh()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    QDBusInterface props(Service, QStringLiteral("/"), PropertiesIface, bus);
    const QDBusReply<QDBusVariant> calls = props.call(QStringLiteral("Get"), ManagerIface,
                                                      QStringLiteral("voiceCalls"));
    bool ringing = false;
    if (calls.isValid()) {
        const QStringList paths = calls.value().variant().toStringList();
        QSet<QString> current;
        for (const QString &path : paths) {
            current.insert(path);
            watchCall(path);
            QDBusInterface callProps(Service, path, PropertiesIface, bus);
            const QDBusReply<QVariantMap> all = callProps.call(QStringLiteral("GetAll"), CallIface);
            if (all.isValid() && isRinging(all.value()))
                ringing = true;
        }
        m_watched.intersect(current);
    }

    if (ringing != m_ringing) {
        m_ringing = ringing;
        Q_EMIT ringingChanged(ringing);
    }
}

} // namespace lightsd
