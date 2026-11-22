// SPDX-License-Identifier: GPL-2.0-only
// lightsd: decides what the lights show.
//
// Events, highest priority first: call > notification > charging. The
// highest active event owns every light (lights it leaves out stay off), so
// the charging meter never shows through the gaps of a blink; lower events
// keep their clocks and resume when it ends. A preview overrides all of them.
//
// - call:         while voicecall-manager reports a ringing call
// - notification: once per new notification, until its effect finishes
// - charging:     while plugged in, hidden after hide_after seconds without
//                 movement (the accelerometer only runs while plugged in)
#pragma once

#include "effects/effect.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>

#include <map>
#include <memory>

namespace lightsd {

class CallSource;
class KeepAlive;
class MotionSource;
class NotificationSource;
class Output;
class PowerSource;
class Settings;

class Engine : public QObject
{
    Q_OBJECT
public:
    Engine(const Description &d, Settings &settings, Output &output, QObject *parent = nullptr);
    ~Engine() override;

    bool start(QString *error);

    // Plays an effect from the description once, on top of everything.
    bool preview(const QString &effect, double seconds, QString *error);

private Q_SLOTS:
    void refresh();
    void tick();

private:
    struct Playing
    {
        std::unique_ptr<Effect> effect;
        QElapsedTimer clock;
        double duration = -1.0;   // seconds; < 0: until the effect ends
    };

    bool activate(const QString &event);   // starts its effect, no redraw
    void begin(const QString &event);      // activate() + redraw
    void end(const QString &event);
    void reloadEffects();
    void updateMotion();
    bool chargingVisible() const;
    bool render();   // true while something is playing

    const Description &m_d;
    Settings &m_settings;
    Output &m_output;

    PowerSource *m_power;
    MotionSource *m_motion;
    NotificationSource *m_notifications;
    CallSource *m_calls;
    KeepAlive *m_keepAlive;

    std::map<QString, Playing> m_active;   // event -> effect
    std::unique_ptr<Playing> m_preview;
    QElapsedTimer m_sinceWake;             // last plug-in or movement
    double m_hideAfter = 30.0;
    QTimer m_timer;
};

} // namespace lightsd
