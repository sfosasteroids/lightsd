// SPDX-License-Identifier: GPL-2.0-only
// lightsd: session-bus API, used by Settings > Lights.
//
//   service   org.lightsd
//   object    /org/lightsd
//   interface org.lightsd.Lights
//     Capabilities() -> s   JSON: device name, events, effect choices, labels
//     Preview(s effect, d seconds)
#pragma once

#include <QDBusContext>
#include <QObject>

namespace lightsd {

class Description;
class Engine;

class Service : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.lightsd.Lights")
public:
    static constexpr const char *Name = "org.lightsd";
    static constexpr const char *Path = "/org/lightsd";

    Service(const Description &d, Engine &engine, QObject *parent = nullptr);

    bool registerOnBus(QString *error);

    // Also used by `lightsd --capabilities`.
    static QString capabilities(const Description &d);

public Q_SLOTS:
    Q_SCRIPTABLE QString Capabilities() const;
    Q_SCRIPTABLE void Preview(const QString &effect, double seconds);

private:
    const Description &m_d;
    Engine &m_engine;
};

} // namespace lightsd
