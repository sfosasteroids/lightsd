// SPDX-License-Identifier: GPL-2.0-only
#include "notificationsource.h"
#include "dbusmonitor.h"

#include <gio/gio.h>

namespace lightsd {

namespace {

// Notify(s app_name, u replaces_id, s icon, s summary, s body, as actions,
//        a{sv} hints, i timeout) -> should this light up?
bool worthLighting(GDBusMessage *message)
{
    GVariant *body = g_dbus_message_get_body(message);
    if (!body || !g_variant_is_of_type(body, G_VARIANT_TYPE("(susssasa{sv}i)")))
        return false;

    guint32 replacesId = 0;
    GVariant *hints = nullptr;
    g_variant_get_child(body, 1, "u", &replacesId);
    g_variant_get_child(body, 6, "@a{sv}", &hints);

    gboolean transient = FALSE;
    g_variant_lookup(hints, "transient", "b", &transient);

    bool feedback = false;
    if (GVariant *fb = g_variant_lookup_value(hints, "x-nemo-feedback", nullptr)) {
        if (g_variant_is_of_type(fb, G_VARIANT_TYPE_STRING))
            feedback = g_variant_get_string(fb, nullptr)[0] != '\0';
        else if (g_variant_is_of_type(fb, G_VARIANT_TYPE_STRING_ARRAY))
            feedback = g_variant_n_children(fb) > 0;
        g_variant_unref(fb);
    }
    g_variant_unref(hints);

    if (transient)
        return false;
    return feedback || replacesId == 0;
}

} // namespace

NotificationSource::NotificationSource(QObject *parent)
    : QObject(parent)
{
}

NotificationSource::~NotificationSource() = default;

bool NotificationSource::start(QString *error)
{
    m_monitor.reset(new DBusMonitor(
        {QStringLiteral("type='method_call',interface='org.freedesktop.Notifications',member='Notify'")},
        [this](GDBusMessage *message) {
            if (g_dbus_message_get_message_type(message) == G_DBUS_MESSAGE_TYPE_METHOD_CALL
                && worthLighting(message))
                Q_EMIT notified();
        }));
    return m_monitor->start(error);
}

} // namespace lightsd
