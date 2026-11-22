// SPDX-License-Identifier: GPL-2.0-only
#include "engine.h"

#include "config.h"
#include "output.h"
#include "settings.h"
#include "sources/callsource.h"
#include "sources/keepalive.h"
#include "sources/motionsource.h"
#include "sources/notificationsource.h"
#include "sources/powersource.h"

namespace lightsd {

namespace {
const QString Call = QStringLiteral("call");
const QString Notification = QStringLiteral("notification");
const QString Charging = QStringLiteral("charging");
const QString Priority[] = {Call, Notification, Charging};
} // namespace

Engine::Engine(const Description &d, Settings &settings, Output &output, QObject *parent)
    : QObject(parent)
    , m_d(d)
    , m_settings(settings)
    , m_output(output)
    , m_power(new PowerSource(this))
    , m_motion(new MotionSource(this))
    , m_notifications(new NotificationSource(this))
    , m_calls(new CallSource(this))
    , m_keepAlive(new KeepAlive(this))
{
    m_hideAfter = d.events().value(Charging).toObject().value(QStringLiteral("hide_after")).toDouble(30.0);
    m_timer.setInterval(TickMs);
    connect(&m_timer, &QTimer::timeout, this, &Engine::tick);

    connect(&m_settings, &Settings::changed, this, [this]() {
        reloadEffects();
        refresh();
    });

    bool wasPlugged = false;
    connect(m_power, &PowerSource::changed, this, [this, wasPlugged]() mutable {
        if (m_power->plugged() && !wasPlugged)
            m_sinceWake.start();
        wasPlugged = m_power->plugged();
        refresh();
    });
    connect(m_motion, &MotionSource::moved, this, [this]() {
        m_sinceWake.start();
        refresh();
    });
    connect(m_notifications, &NotificationSource::notified, this, [this]() { begin(Notification); });
    connect(m_calls, &CallSource::ringingChanged, this, [this](bool ringing) {
        if (ringing)
            begin(Call);
        else
            end(Call);
    });
}

Engine::~Engine()
{
    m_output.clear();
}

bool Engine::start(QString *error)
{
    if (!m_notifications->start(error))
        return false;
    if (m_power->plugged())
        m_sinceWake.start();
    if (m_calls->ringing())
        begin(Call);
    refresh();
    return true;
}

bool Engine::preview(const QString &effect, double seconds, QString *error)
{
    if (!m_d.effects().contains(effect)) {
        if (error)
            *error = QStringLiteral("unknown effect: %1").arg(effect);
        return false;
    }
    auto playing = std::make_unique<Playing>();
    playing->effect = Effect::create(m_d, QJsonValue(effect), error);
    if (!playing->effect)
        return false;
    playing->duration = seconds;
    playing->clock.start();
    m_preview = std::move(playing);
    refresh();
    return true;
}

void Engine::begin(const QString &event)
{
    if (activate(event))
        refresh();
}

bool Engine::activate(const QString &event)
{
    if (!m_settings.enabled(event))
        return false;
    QString error;
    Playing playing;
    playing.effect = Effect::create(m_d, QJsonValue(m_settings.effect(event)), &error);
    if (!playing.effect) {
        qWarning("lightsd: %s: %s", qPrintable(event), qPrintable(error));
        return false;
    }
    playing.clock.start();
    m_active[event] = std::move(playing);
    return true;
}

void Engine::end(const QString &event)
{
    if (m_active.erase(event))
        refresh();
}

// A changed choice applies to effects already playing; their clocks keep running.
void Engine::reloadEffects()
{
    for (auto it = m_active.begin(); it != m_active.end();) {
        if (!m_settings.enabled(it->first)) {
            it = m_active.erase(it);
            continue;
        }
        if (auto effect = Effect::create(m_d, QJsonValue(m_settings.effect(it->first))))
            it->second.effect = std::move(effect);
        ++it;
    }
}

void Engine::updateMotion()
{
    const bool wanted = m_power->plugged() && m_settings.enabled(Charging);
    if (wanted)
        m_motion->start();
    else
        m_motion->stop();
}

bool Engine::chargingVisible() const
{
    return m_power->plugged() && m_settings.enabled(Charging) && m_sinceWake.isValid()
           && m_sinceWake.elapsed() < m_hideAfter * 1000.0;
}

void Engine::refresh()
{
    updateMotion();
    if (render()) {
        if (!m_timer.isActive())
            m_timer.start();
    }
}

void Engine::tick()
{
    if (!render())
        m_timer.stop();
}

bool Engine::render()
{
    const bool showCharging = chargingVisible();
    if (showCharging && !m_active.count(Charging))
        activate(Charging);
    else if (!showCharging)
        m_active.erase(Charging);

    Context ctx;
    ctx.level = m_power->level();
    const double brightness = m_settings.brightness();

    if (m_preview) {
        const double t = m_preview->clock.elapsed() / 1000.0;
        Frame frame;
        if (t < m_preview->duration && m_preview->effect->render(t, ctx, frame)) {
            m_output.show(frame, brightness);
            return true;
        }
        m_preview.reset();
    }

    Frame frame;
    bool playing = false;
    for (const QString &event : Priority) {
        auto it = m_active.find(event);
        if (it == m_active.end())
            continue;
        Frame f;
        if (!it->second.effect->render(it->second.clock.elapsed() / 1000.0, ctx, f)) {
            m_active.erase(it);
            continue;
        }
        frame = f;
        playing = true;
        break;
    }

    m_output.show(frame, brightness);
    m_keepAlive->setActive(m_active.count(Call) || m_active.count(Notification));
    return playing;
}

} // namespace lightsd
