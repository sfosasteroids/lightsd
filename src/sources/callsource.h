// SPDX-License-Identifier: GPL-2.0-only
// lightsd: incoming calls from voicecall-manager (org.nemomobile.voicecall,
// session bus), the layer the Sailfish call UI itself uses; ringing means a
// call in state "incoming" or "waiting".
#pragma once

#include <QObject>
#include <QSet>

class QDBusServiceWatcher;

namespace lightsd {

class CallSource : public QObject
{
    Q_OBJECT
public:
    explicit CallSource(QObject *parent = nullptr);

    bool ringing() const { return m_ringing; }

Q_SIGNALS:
    void ringingChanged(bool ringing);

private Q_SLOTS:
    void refresh();

private:
    void watchCall(const QString &path);

    QDBusServiceWatcher *m_watcher;
    QSet<QString> m_watched;
    bool m_ringing = false;
};

} // namespace lightsd
