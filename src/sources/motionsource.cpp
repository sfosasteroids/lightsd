// SPDX-License-Identifier: GPL-2.0-only
#include "motionsource.h"

#include <QCoreApplication>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusReply>

#include <cstdlib>

namespace lightsd {

namespace {
const QString Service = QStringLiteral("com.nokia.SensorService");
const QString Sensor = QStringLiteral("accelerometersensor");
constexpr int PollMs = 500;
constexpr int ThresholdMg = 80;   // change on any axis that counts as movement
} // namespace

MotionSource::MotionSource(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(PollMs);
    connect(&m_timer, &QTimer::timeout, this, &MotionSource::poll);
}

MotionSource::~MotionSource()
{
    stop();
}

void MotionSource::start()
{
    if (running())
        return;
    QDBusConnection bus = QDBusConnection::systemBus();
    QDBusInterface manager(Service, QStringLiteral("/SensorManager"), QStringLiteral("local.SensorManager"), bus);
    manager.call(QStringLiteral("loadPlugin"), Sensor);
    const QDBusReply<int> session = manager.call(QStringLiteral("requestSensor"), Sensor,
                                                 qint64(QCoreApplication::applicationPid()));
    if (!session.isValid() || session.value() < 0) {
        qWarning("lightsd: accelerometer unavailable: %s", qPrintable(session.error().message()));
        return;
    }
    m_session = session.value();
    m_sensor = new QDBusInterface(Service, QStringLiteral("/SensorManager/") + Sensor,
                                  QStringLiteral("local.AccelerometerSensor"), bus, this);
    m_sensor->call(QStringLiteral("setInterval"), m_session, 200);
    m_sensor->call(QStringLiteral("start"), m_session);
    m_previous.clear();
    m_timer.start();
}

void MotionSource::stop()
{
    if (!running())
        return;
    m_timer.stop();
    m_sensor->call(QStringLiteral("stop"), m_session);
    QDBusInterface manager(Service, QStringLiteral("/SensorManager"), QStringLiteral("local.SensorManager"),
                           QDBusConnection::systemBus());
    manager.call(QStringLiteral("releaseSensor"), Sensor, m_session, qint64(QCoreApplication::applicationPid()));
    delete m_sensor;
    m_sensor = nullptr;
    m_session = -1;
}

// xyz() returns a struct of (timestamp, x, y, z); read it generically.
void MotionSource::poll()
{
    const QDBusMessage reply = m_sensor->call(QStringLiteral("xyz"));
    if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty())
        return;
    const QDBusArgument arg = reply.arguments().first().value<QDBusArgument>();
    QVector<int> values;
    arg.beginStructure();
    while (!arg.atEnd())
        values.append(arg.asVariant().toInt());
    arg.endStructure();
    if (values.size() < 3)
        return;
    const QVector<int> xyz = values.mid(values.size() - 3);

    if (m_previous.size() == 3) {
        for (int k = 0; k < 3; ++k) {
            if (std::abs(xyz[k] - m_previous[k]) > ThresholdMg) {
                Q_EMIT moved();
                break;
            }
        }
    }
    m_previous = xyz;
}

} // namespace lightsd
