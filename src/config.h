// SPDX-License-Identifier: GPL-2.0-only
// lightsd: system-level configuration (/etc/lightsd/lightsd.conf).
#pragma once

#include <QSettings>
#include <QString>

namespace lightsd {

// Frame clock of the engine. Backends further limit their own rate.
constexpr int TickMs = 40;

// Version of the device description format this build understands.
constexpr int DescriptionFormat = 1;

struct SystemConfig
{
    // Device description: a name under LIGHTSD_DATADIR/devices or a path.
    QString description;
    // Group that may write the description's light files (lightsd-permissions).
    QString writerGroup = QStringLiteral("users");

    static SystemConfig load()
    {
        SystemConfig c;
        QSettings s(QStringLiteral(LIGHTSD_SYSCONFDIR "/lightsd.conf"), QSettings::IniFormat);
        const QByteArray env = qgetenv("LIGHTSD_DESCRIPTION");
        c.description = env.isEmpty() ? s.value(QStringLiteral("description")).toString()
                                      : QString::fromLocal8Bit(env);
        c.writerGroup = s.value(QStringLiteral("group"), c.writerGroup).toString();
        return c;
    }

    QString descriptionPath() const
    {
        if (description.isEmpty() || description.startsWith(QLatin1Char('/')))
            return description;
        return QStringLiteral(LIGHTSD_DATADIR "/devices/") + description + QStringLiteral(".json");
    }
};

} // namespace lightsd
