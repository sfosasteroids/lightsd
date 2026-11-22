// SPDX-License-Identifier: GPL-2.0-only
// lightsd: reports when the phone is moved (sensorfw accelerometer over
// D-Bus), so the charging meter can hide when the phone lies still.
// Only runs while started.
#pragma once

#include <QObject>
#include <QTimer>
#include <QVector>

class QDBusInterface;

namespace lightsd {

class MotionSource : public QObject
{
    Q_OBJECT
public:
    explicit MotionSource(QObject *parent = nullptr);
    ~MotionSource() override;

    void start();
    void stop();
    bool running() const { return m_session >= 0; }

Q_SIGNALS:
    void moved();

private Q_SLOTS:
    void poll();

private:
    QDBusInterface *m_sensor = nullptr;
    int m_session = -1;
    QVector<int> m_previous;
    QTimer m_timer;
};

} // namespace lightsd
