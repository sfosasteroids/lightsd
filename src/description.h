// SPDX-License-Identifier: GPL-2.0-only
// lightsd: per-device light description (format 1).
//
// The description is the only device-specific part. It lists the backends
// (how values reach hardware), the elements (individual lights with abstract
// coordinates), groups, roles, calibration, effects, events and the choices
// offered to the user. Effects never address backend indices directly.
#pragma once

#include <QHash>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QStringList>
#include <QVector>

#include <cmath>

namespace lightsd {

struct Element
{
    QString id;
    QString backend;
    int index = -1;        // sysfs-frame position
    QString path;          // sysfs-files file
    QString led;           // leds-class device name
    QString group;
    double t = 0.5;        // position along its group, 0..1
    double x = NAN;        // optional coordinates, 0..1
    double y = NAN;
    int levels = 256;      // distinct output values
    double gamma = 1.0;
    double min = 0.0;      // lowest visible level once lit
    double scale = 1.0;    // element factor x group calibration
};

// Element indices into Description::elements().
using ElementList = QVector<int>;

struct MatrixInfo
{
    QString group;
    int width = 0;
    int height = 0;
};

class Description
{
public:
    bool load(const QString &path, QString *error);

    const QString &path() const { return m_path; }
    const QString &name() const { return m_name; }
    const QString &uiName() const { return m_uiName; }

    const QVector<Element> &elements() const { return m_elements; }
    QVector<Element> &elements() { return m_elements; }
    const QVector<QJsonObject> &backends() const { return m_backends; }
    const QStringList &groupOrder() const { return m_groupOrder; }
    ElementList group(const QString &name) const { return m_groups.value(name); }
    const MatrixInfo *matrix() const { return m_matrix.width ? &m_matrix : nullptr; }

    const QJsonObject &effects() const { return m_effects; }
    const QJsonObject &events() const { return m_events; }
    const QJsonObject &offer() const { return m_offer; }
    const QJsonObject &labels() const { return m_labels; }
    const QJsonObject &defaults() const { return m_defaults; }

    // Paths the user session must be able to write (lightsd-permissions).
    QStringList writablePaths() const;

    // "all" / group / role / list of those -> elements in display order.
    ElementList resolve(const QJsonValue &target) const;
    // Like resolve(), but keeps the group structure.
    QVector<ElementList> resolveGroups(const QJsonValue &target) const;

private:
    Element makeElement(const QJsonObject &spec, const QString &group) const;
    void addStrip(const QJsonObject &strip);
    void addMatrix(const QJsonObject &matrix);

    QString m_path;
    QString m_name;
    QString m_uiName;
    QVector<QJsonObject> m_backends;
    QVector<Element> m_elements;
    QHash<QString, ElementList> m_groups;
    QStringList m_groupOrder;
    MatrixInfo m_matrix;
    QJsonObject m_roles;
    QJsonObject m_effects;
    QJsonObject m_events;
    QJsonObject m_offer;
    QJsonObject m_labels;
    QJsonObject m_defaults;
};

} // namespace lightsd
