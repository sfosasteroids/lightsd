// SPDX-License-Identifier: GPL-2.0-only
// One file per element (e.g. per-zone *_br files of AW210xx controllers).
#pragma once

#include "backend.h"

namespace lightsd {

class SysfsFilesBackend : public Backend
{
public:
    SysfsFilesBackend(const QJsonObject &spec, ElementList elements);
    bool commit(const Description &d, const Levels &levels, QString *error) override;

private:
    QHash<int, int> m_last;
};

} // namespace lightsd
