// SPDX-License-Identifier: GPL-2.0-only
#include "ledsclassbackend.h"

#include <QFile>

namespace lightsd {

namespace {
QString ledFile(const QString &led, const char *name)
{
    return QStringLiteral("/sys/class/leds/%1/%2").arg(led, QLatin1String(name));
}
} // namespace

LedsClassBackend::LedsClassBackend(const QJsonObject &spec, ElementList elements, Description &d)
    : Backend(spec, std::move(elements))
{
    for (int i : m_elements) {
        QFile f(ledFile(d.elements()[i].led, "max_brightness"));
        bool ok = false;
        const int max = f.open(QIODevice::ReadOnly) ? f.readAll().trimmed().toInt(&ok) : 0;
        if (ok && max > 0)
            d.elements()[i].levels = max + 1;
    }
}

bool LedsClassBackend::commit(const Description &d, const Levels &levels, QString *error)
{
    for (int i : m_elements) {
        const int v = levels.value(i);
        if (m_last.contains(i) && m_last.value(i) == v)
            continue;
        if (!writeFile(ledFile(d.elements()[i].led, "brightness"), QByteArray::number(v), error))
            return false;
        m_last.insert(i, v);
    }
    return true;
}

} // namespace lightsd
