// SPDX-License-Identifier: GPL-2.0-only
// lightsd: charger state and battery level from mce (system bus).
#pragma once

#include <QObject>

namespace lightsd {

class PowerSource : public QObject
{
    Q_OBJECT
public:
    explicit PowerSource(QObject *parent = nullptr);

    bool plugged() const { return m_plugged; }
    double level() const { return m_level; }   // 0..1

Q_SIGNALS:
    void changed();

private Q_SLOTS:
    void onChargerState(const QString &state);
    void onBatteryLevel(int percent);

private:
    bool m_plugged = false;
    double m_level = 0.0;
};

} // namespace lightsd
