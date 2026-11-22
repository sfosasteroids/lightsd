// SPDX-License-Identifier: GPL-2.0-only
#include "service.h"

#include "description.h"
#include "engine.h"

#include <QDBusConnection>
#include <QDBusError>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

namespace lightsd {

namespace {
constexpr double MaxPreviewSeconds = 10.0;
constexpr double DefaultPreviewSeconds = 3.0;
} // namespace

Service::Service(const Description &d, Engine &engine, QObject *parent)
    : QObject(parent)
    , m_d(d)
    , m_engine(engine)
{
}

bool Service::registerOnBus(QString *error)
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    if (!bus.registerObject(QLatin1String(Path), this, QDBusConnection::ExportScriptableSlots)) {
        *error = QStringLiteral("cannot register %1").arg(QLatin1String(Path));
        return false;
    }
    if (!bus.registerService(QLatin1String(Name))) {
        *error = QStringLiteral("cannot own %1: %2").arg(QLatin1String(Name), bus.lastError().message());
        return false;
    }
    return true;
}

// {"name", "ui_name", "brightness": default,
//  "events": {event: {"mandatory", "default", "effect", "offer": [{"id", "label"}]}}}
QString Service::capabilities(const Description &d)
{
    QJsonObject events;
    const QJsonObject &specs = d.events();
    for (auto it = specs.begin(); it != specs.end(); ++it) {
        const QJsonObject spec = it.value().toObject();
        const QString fallback = spec.value(QStringLiteral("effect")).toString();
        QJsonArray offered = d.offer().value(it.key()).toArray();
        if (offered.isEmpty())
            offered.append(fallback);

        QJsonArray offer;
        for (const QJsonValue &id : offered) {
            offer.append(QJsonObject{
                {QStringLiteral("id"), id},
                {QStringLiteral("label"), d.labels().value(id.toString()).toString(id.toString())},
            });
        }
        events.insert(it.key(), QJsonObject{
            {QStringLiteral("mandatory"), spec.value(QStringLiteral("mandatory")).toBool(false)},
            {QStringLiteral("default"), spec.value(QStringLiteral("default")).toBool(true)},
            {QStringLiteral("effect"), fallback},
            {QStringLiteral("offer"), offer},
        });
    }

    const QJsonObject caps{
        {QStringLiteral("name"), d.name()},
        {QStringLiteral("ui_name"), d.uiName()},
        {QStringLiteral("brightness"), d.defaults().value(QStringLiteral("brightness")).toInt(60)},
        {QStringLiteral("events"), events},
    };
    return QString::fromUtf8(QJsonDocument(caps).toJson(QJsonDocument::Compact));
}

QString Service::Capabilities() const
{
    return capabilities(m_d);
}

void Service::Preview(const QString &effect, double seconds)
{
    if (seconds <= 0.0)
        seconds = DefaultPreviewSeconds;
    QString error;
    if (!m_engine.preview(effect, std::min(seconds, MaxPreviewSeconds), &error))
        sendErrorReply(QDBusError::InvalidArgs, error);
}

} // namespace lightsd
