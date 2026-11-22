// SPDX-License-Identifier: GPL-2.0-only
// Standard LED class devices: /sys/class/leds/<led>/brightness.
#pragma once

#include "backend.h"

namespace lightsd {

class LedsClassBackend : public Backend
{
public:
    // Reads each LED's max_brightness into the element's level count.
    LedsClassBackend(const QJsonObject &spec, ElementList elements, Description &d);
    bool commit(const Description &d, const Levels &levels, QString *error) override;

private:
    QHash<int, int> m_last;
};

} // namespace lightsd
