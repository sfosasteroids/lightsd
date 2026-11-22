// SPDX-License-Identifier: GPL-2.0-only
// lightsd: backends deliver quantised element values to the hardware.
#pragma once

#include "description.h"

#include <QHash>
#include <QJsonObject>
#include <QString>

#include <memory>

namespace lightsd {

// Element index -> integer level (0 = off).
using Levels = QHash<int, int>;

class Backend
{
public:
    Backend(const QJsonObject &spec, ElementList elements);
    virtual ~Backend() = default;

    const QString &id() const { return m_id; }
    const ElementList &elements() const { return m_elements; }
    int maxFps() const { return m_maxFps; }

    // Writes one frame. Returns false and sets *error on failure.
    virtual bool commit(const Description &d, const Levels &levels, QString *error) = 0;

    static std::unique_ptr<Backend> create(const QJsonObject &spec, Description &d, QString *error);

protected:
    static bool writeFile(const QString &path, const QByteArray &value, QString *error);

    QString m_id;
    ElementList m_elements;
    int m_maxFps;
};

} // namespace lightsd
