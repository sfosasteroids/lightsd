// SPDX-License-Identifier: GPL-2.0-only
#include "backend.h"
#include "backends/ledsclassbackend.h"
#include "backends/sysfsfilesbackend.h"
#include "backends/sysfsframebackend.h"

#include <QFile>

namespace lightsd {

Backend::Backend(const QJsonObject &spec, ElementList elements)
    : m_id(spec.value(QStringLiteral("id")).toString())
    , m_elements(std::move(elements))
    , m_maxFps(spec.value(QStringLiteral("max_fps")).toInt(25))
{
}

std::unique_ptr<Backend> Backend::create(const QJsonObject &spec, Description &d, QString *error)
{
    const QString id = spec.value(QStringLiteral("id")).toString();
    ElementList mine;
    for (int i = 0; i < d.elements().size(); ++i)
        if (d.elements()[i].backend == id)
            mine.append(i);

    const QString type = spec.value(QStringLiteral("type")).toString();
    if (type == QLatin1String("sysfs-frame"))
        return std::make_unique<SysfsFrameBackend>(spec, mine);
    if (type == QLatin1String("sysfs-files"))
        return std::make_unique<SysfsFilesBackend>(spec, mine);
    if (type == QLatin1String("leds-class"))
        return std::make_unique<LedsClassBackend>(spec, mine, d);
    *error = QStringLiteral("backend %1: unknown type '%2'").arg(id, type);
    return nullptr;
}

bool Backend::writeFile(const QString &path, const QByteArray &value, QString *error)
{
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Unbuffered) || f.write(value) != value.size()) {
        *error = QStringLiteral("%1: %2").arg(path, f.errorString());
        return false;
    }
    return true;
}

} // namespace lightsd
