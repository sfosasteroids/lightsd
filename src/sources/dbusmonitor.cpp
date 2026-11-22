// SPDX-License-Identifier: GPL-2.0-only
#include "dbusmonitor.h"

#include <gio/gio.h>

#include <QMetaObject>

namespace lightsd {

DBusMonitor::DBusMonitor(QStringList matchRules, Handler handler, QObject *parent)
    : QObject(parent)
    , m_rules(std::move(matchRules))
    , m_handler(std::move(handler))
{
    // Messages cross from the GDBus worker thread in a queued call.
    qRegisterMetaType<quintptr>("quintptr");
}

DBusMonitor::~DBusMonitor()
{
    if (m_connection) {
        if (m_filterId)
            g_dbus_connection_remove_filter(m_connection, m_filterId);
        g_dbus_connection_close_sync(m_connection, nullptr, nullptr);
        g_object_unref(m_connection);
    }
}

bool DBusMonitor::start(QString *error)
{
    GError *gerror = nullptr;
    gchar *address = g_dbus_address_get_for_bus_sync(G_BUS_TYPE_SESSION, nullptr, &gerror);
    if (address) {
        m_connection = g_dbus_connection_new_for_address_sync(
            address,
            GDBusConnectionFlags(G_DBUS_CONNECTION_FLAGS_AUTHENTICATION_CLIENT
                                 | G_DBUS_CONNECTION_FLAGS_MESSAGE_BUS_CONNECTION),
            nullptr, nullptr, &gerror);
        g_free(address);
    }
    if (!m_connection) {
        *error = QString::fromUtf8(gerror ? gerror->message : "no session bus");
        g_clear_error(&gerror);
        return false;
    }

    m_filterId = g_dbus_connection_add_filter(m_connection, &DBusMonitor::filter, this, nullptr);

    GVariantBuilder rules;
    g_variant_builder_init(&rules, G_VARIANT_TYPE("as"));
    for (const QString &rule : m_rules)
        g_variant_builder_add(&rules, "s", rule.toUtf8().constData());
    GVariant *reply = g_dbus_connection_call_sync(
        m_connection, "org.freedesktop.DBus", "/org/freedesktop/DBus", "org.freedesktop.DBus.Monitoring",
        "BecomeMonitor", g_variant_new("(asu)", &rules, 0u), nullptr, G_DBUS_CALL_FLAGS_NONE, -1, nullptr, &gerror);
    if (!reply) {
        *error = QString::fromUtf8(gerror->message);
        g_clear_error(&gerror);
        return false;
    }
    g_variant_unref(reply);
    return true;
}

// Runs on the GDBus worker thread: hand the message to the main thread.
GDBusMessage *DBusMonitor::filter(GDBusConnection *, GDBusMessage *message, int incoming, void *self)
{
    auto *monitor = static_cast<DBusMonitor *>(self);
    if (incoming) {
        g_object_ref(message);
        if (!QMetaObject::invokeMethod(monitor, "deliver", Qt::QueuedConnection,
                                       Q_ARG(quintptr, reinterpret_cast<quintptr>(message))))
            g_object_unref(message);
        // Consume method calls: GDBus would answer them with UnknownMethod,
        // and the bus disconnects monitors that send. Replies (including the
        // one to BecomeMonitor) and signals go on to GDBus unchanged.
        if (g_dbus_message_get_message_type(message) == G_DBUS_MESSAGE_TYPE_METHOD_CALL) {
            g_object_unref(message);
            return nullptr;
        }
    }
    return message;
}

void DBusMonitor::deliver(quintptr message)
{
    auto *msg = reinterpret_cast<GDBusMessage *>(message);
    m_handler(msg);
    g_object_unref(msg);
}

} // namespace lightsd
