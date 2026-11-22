// SPDX-License-Identifier: GPL-2.0-only
// lightsd: new notifications, seen as org.freedesktop.Notifications.Notify
// calls to lipstick on the session bus.
//
// Counted: notifications that ask for feedback (x-nemo-feedback, i.e. they
// would play a sound or vibrate) and new non-transient notifications.
// Not counted: transient ones (previews, OSD-like) and silent updates.
#pragma once

#include <QObject>

#include <memory>

namespace lightsd {

class DBusMonitor;

class NotificationSource : public QObject
{
    Q_OBJECT
public:
    explicit NotificationSource(QObject *parent = nullptr);
    ~NotificationSource() override;

    bool start(QString *error);

Q_SIGNALS:
    void notified();

private:
    std::unique_ptr<DBusMonitor> m_monitor;
};

} // namespace lightsd
