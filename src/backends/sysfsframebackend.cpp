// SPDX-License-Identifier: GPL-2.0-only
#include "sysfsframebackend.h"

#include <QVector>

namespace lightsd {

SysfsFrameBackend::SysfsFrameBackend(const QJsonObject &spec, ElementList elements)
    : Backend(spec, std::move(elements))
    , m_path(spec.value(QStringLiteral("path")).toString())
    , m_count(spec.value(QStringLiteral("count")).toInt())
    , m_separator(spec.value(QStringLiteral("separator")).toString(QStringLiteral(" ")).toUtf8())
{
    const QJsonObject enable = spec.value(QStringLiteral("enable")).toObject();
    m_enablePath = enable.value(QStringLiteral("path")).toString();
    m_enableOn = enable.value(QStringLiteral("on")).toString().toUtf8();
    m_enableOff = enable.value(QStringLiteral("off")).toString().toUtf8();
}

bool SysfsFrameBackend::commit(const Description &d, const Levels &levels, QString *error)
{
    QVector<int> frame(m_count, 0);
    bool lit = false;
    for (int i : m_elements) {
        const int index = d.elements()[i].index;
        if (index < 0 || index >= m_count)
            continue;
        frame[index] = levels.value(i);
        lit = lit || frame[index] > 0;
    }

    if (lit && !m_enabled && !m_enablePath.isEmpty())
        m_enabled = writeFile(m_enablePath, m_enableOn, error);

    QByteArray line;
    for (int k = 0; k < m_count; ++k) {
        if (k)
            line += m_separator;
        line += QByteArray::number(frame[k]);
    }
    if (!writeFile(m_path, line, error))
        return false;

    if (!lit && m_enabled && !m_enablePath.isEmpty()) {
        writeFile(m_enablePath, m_enableOff, error);
        m_enabled = false;
    }
    return true;
}

} // namespace lightsd
