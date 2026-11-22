// SPDX-License-Identifier: GPL-2.0-only
// One file takes all values at once (e.g. the AW20036's frame_brightness),
// with an optional enable file switched on while anything is lit.
#pragma once

#include "backend.h"

namespace lightsd {

class SysfsFrameBackend : public Backend
{
public:
    SysfsFrameBackend(const QJsonObject &spec, ElementList elements);
    bool commit(const Description &d, const Levels &levels, QString *error) override;

private:
    QString m_path;
    int m_count;
    QByteArray m_separator;
    QString m_enablePath;
    QByteArray m_enableOn;
    QByteArray m_enableOff;
    bool m_enabled = false;
};

} // namespace lightsd
