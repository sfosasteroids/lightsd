// SPDX-License-Identifier: GPL-2.0-only
// lightsd: a private session-bus connection turned into a monitor
// (org.freedesktop.DBus.Monitoring.BecomeMonitor), delivering matching
// messages on the Qt main thread. QtDBus cannot observe method calls sent
// to other services, so this uses GDBus.
#pragma once

#include <QObject>
#include <QStringList>

#include <functional>

typedef struct _GDBusConnection GDBusConnection;
typedef struct _GDBusMessage GDBusMessage;

namespace lightsd {

class DBusMonitor : public QObject
{
    Q_OBJECT
public:
    // The handler runs on the main thread; the message is valid during the call.
    using Handler = std::function<void(GDBusMessage *)>;

    DBusMonitor(QStringList matchRules, Handler handler, QObject *parent = nullptr);
    ~DBusMonitor() override;

    bool start(QString *error);

private Q_SLOTS:
    void deliver(quintptr message);

private:
    static GDBusMessage *filter(GDBusConnection *, GDBusMessage *message, int incoming, void *self);

    QStringList m_rules;
    Handler m_handler;
    GDBusConnection *m_connection = nullptr;
    unsigned m_filterId = 0;
};

} // namespace lightsd
