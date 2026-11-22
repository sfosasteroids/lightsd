// SPDX-License-Identifier: GPL-2.0-only
#include "sysfsfilesbackend.h"

namespace lightsd {

SysfsFilesBackend::SysfsFilesBackend(const QJsonObject &spec, ElementList elements)
    : Backend(spec, std::move(elements))
{
}

bool SysfsFilesBackend::commit(const Description &d, const Levels &levels, QString *error)
{
    for (int i : m_elements) {
        const int v = levels.value(i);
        if (m_last.contains(i) && m_last.value(i) == v)
            continue;
        if (!writeFile(d.elements()[i].path, QByteArray::number(v), error))
            return false;
        m_last.insert(i, v);
    }
    return true;
}

} // namespace lightsd
