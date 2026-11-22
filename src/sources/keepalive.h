// SPDX-License-Identifier: GPL-2.0-only
// lightsd: keeps the CPU awake while an effect plays (mce cpu keepalive,
// renewed within mce's keepalive period).
#pragma once

#include <QObject>
#include <QTimer>

namespace lightsd {

class KeepAlive : public QObject
{
    Q_OBJECT
public:
    explicit KeepAlive(QObject *parent = nullptr);
    ~KeepAlive() override;

    void setActive(bool active);

private Q_SLOTS:
    void renew();

private:
    void call(const char *method);

    QTimer m_timer;
    bool m_active = false;
};

} // namespace lightsd
