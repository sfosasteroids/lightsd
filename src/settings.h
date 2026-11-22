// SPDX-License-Identifier: GPL-2.0-only
// lightsd: user settings in dconf, shared with Settings > Lights:
//   /desktop/lightsd/brightness          int 10..255
//   /desktop/lightsd/<event>/enabled     bool
//   /desktop/lightsd/<event>/effect      string (an effect offered for it)
// Unset keys fall back to the description's defaults.
#pragma once

#include "description.h"

#include <QHash>
#include <QObject>

class MGConfItem;

namespace lightsd {

class Settings : public QObject
{
    Q_OBJECT
public:
    static constexpr const char *Root = "/desktop/lightsd";

    explicit Settings(const Description &d, QObject *parent = nullptr);

    double brightness() const;              // 0..1
    bool enabled(const QString &event) const;
    QString effect(const QString &event) const;

Q_SIGNALS:
    void changed();

private:
    MGConfItem *watch(const QString &key);

    const Description &m_d;
    MGConfItem *m_brightness;
    QHash<QString, MGConfItem *> m_enabled;   // event -> item
    QHash<QString, MGConfItem *> m_effect;    // event -> item
};

} // namespace lightsd
