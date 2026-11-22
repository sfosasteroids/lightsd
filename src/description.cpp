// SPDX-License-Identifier: GPL-2.0-only
#include "description.h"
#include "config.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

namespace lightsd {

namespace {

double optNumber(const QJsonValue &v)
{
    return v.isDouble() ? v.toDouble() : NAN;
}

double lerp(double a, double b, double t)
{
    return std::isnan(a) ? NAN : a + (b - a) * t;
}

} // namespace

bool Description::load(const QString &path, QString *error)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        *error = QStringLiteral("%1: %2").arg(path, file.errorString());
        return false;
    }
    QJsonParseError parseError;
    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &parseError);
    if (!doc.isObject()) {
        *error = QStringLiteral("%1: %2").arg(path, parseError.errorString());
        return false;
    }
    const QJsonObject d = doc.object();
    if (d.value(QStringLiteral("format")).toInt() != DescriptionFormat) {
        *error = QStringLiteral("%1: unsupported format (want %2)").arg(path).arg(DescriptionFormat);
        return false;
    }

    m_path = path;
    m_name = d.value(QStringLiteral("name")).toString();
    m_uiName = d.value(QStringLiteral("ui_name")).toString(QStringLiteral("Lights"));

    for (const QJsonValue &b : d.value(QStringLiteral("backends")).toArray())
        m_backends.append(b.toObject());

    for (const QJsonValue &v : d.value(QStringLiteral("elements")).toArray()) {
        const QJsonObject item = v.toObject();
        if (item.contains(QStringLiteral("strip")))
            addStrip(item.value(QStringLiteral("strip")).toObject());
        else if (item.contains(QStringLiteral("matrix")))
            addMatrix(item.value(QStringLiteral("matrix")).toObject());
        else
            m_elements.append(makeElement(item, item.value(QStringLiteral("group")).toString(QStringLiteral("default"))));
    }

    for (int i = 0; i < m_elements.size(); ++i) {
        if (!m_groups.contains(m_elements[i].group))
            m_groupOrder.append(m_elements[i].group);
        m_groups[m_elements[i].group].append(i);
    }
    for (ElementList &g : m_groups)
        std::stable_sort(g.begin(), g.end(), [this](int a, int b) { return m_elements[a].t < m_elements[b].t; });

    const QJsonArray order = d.value(QStringLiteral("group_order")).toArray();
    if (!order.isEmpty()) {
        m_groupOrder.clear();
        for (const QJsonValue &g : order)
            m_groupOrder.append(g.toString());
    }

    // Calibration scales whole groups before gamma, so one user brightness
    // looks the same on physically different lights.
    const QJsonObject calibration = d.value(QStringLiteral("calibration")).toObject();
    for (auto it = calibration.begin(); it != calibration.end(); ++it)
        for (int i : m_groups.value(it.key()))
            m_elements[i].scale *= it.value().toDouble(1.0);

    m_roles = d.value(QStringLiteral("roles")).toObject();
    m_effects = d.value(QStringLiteral("effects")).toObject();
    m_events = d.value(QStringLiteral("events")).toObject();
    m_offer = d.value(QStringLiteral("offer")).toObject();
    m_labels = d.value(QStringLiteral("labels")).toObject();
    m_defaults = d.value(QStringLiteral("defaults")).toObject();
    return true;
}

Element Description::makeElement(const QJsonObject &spec, const QString &group) const
{
    Element e;
    e.id = spec.value(QStringLiteral("id")).toString();
    e.backend = spec.value(QStringLiteral("backend")).toString();
    e.index = spec.value(QStringLiteral("index")).toInt(-1);
    e.path = spec.value(QStringLiteral("path")).toString();
    e.led = spec.value(QStringLiteral("led")).toString();
    e.group = group;
    e.t = spec.value(QStringLiteral("t")).toDouble(0.5);
    e.x = optNumber(spec.value(QStringLiteral("x")));
    e.y = optNumber(spec.value(QStringLiteral("y")));
    e.levels = spec.value(QStringLiteral("levels")).toInt(256);
    e.gamma = spec.value(QStringLiteral("gamma")).toDouble(1.0);
    e.min = spec.value(QStringLiteral("min")).toDouble(0.0);
    e.scale = spec.value(QStringLiteral("scale")).toDouble(1.0);
    return e;
}

// A strip: consecutive backend indices, left to right (t 0 -> 1).
void Description::addStrip(const QJsonObject &strip)
{
    const QString group = strip.value(QStringLiteral("group")).toString();
    const QJsonArray indices = strip.value(QStringLiteral("indices")).toArray();
    const int first = indices.at(0).toInt();
    const int n = indices.at(1).toInt() - first + 1;
    const QJsonArray xs = strip.value(QStringLiteral("x")).toArray();
    const QJsonArray ys = strip.value(QStringLiteral("y")).toArray();
    for (int k = 0; k < n; ++k) {
        const double t = n == 1 ? 0.5 : double(k) / (n - 1);
        Element e = makeElement(strip, group);
        e.id = QStringLiteral("%1%2").arg(group).arg(k + 1);
        e.index = first + k;
        e.t = t;
        e.x = lerp(optNumber(xs.at(0)), optNumber(xs.at(1)), t);
        e.y = lerp(optNumber(ys.at(0)), optNumber(ys.at(1)), t);
        m_elements.append(e);
    }
}

// A matrix: grid cells ('#' in the mask) numbered row-major from "first".
void Description::addMatrix(const QJsonObject &matrix)
{
    const QString group = matrix.value(QStringLiteral("group")).toString();
    const QJsonArray rows = matrix.value(QStringLiteral("mask")).toArray();
    int width = 0;
    for (const QJsonValue &r : rows)
        width = std::max(width, r.toString().size());
    const int height = rows.size();

    QVector<QPair<int, int>> cells;
    for (int r = 0; r < height; ++r) {
        const QString row = rows.at(r).toString();
        for (int c = 0; c < row.size(); ++c)
            if (row.at(c) == QLatin1Char('#'))
                cells.append({c, r});
    }
    int index = matrix.value(QStringLiteral("first")).toInt(0);
    for (int k = 0; k < cells.size(); ++k) {
        Element e = makeElement(matrix, group);
        e.id = QStringLiteral("%1_%2_%3").arg(group).arg(cells[k].first).arg(cells[k].second);
        e.index = index++;
        e.t = double(k) / std::max(1, int(cells.size()) - 1);
        e.x = (cells[k].first + 0.5) / width;
        e.y = (cells[k].second + 0.5) / height;
        m_elements.append(e);
    }
    m_matrix = {group, width, height};
}

QStringList Description::writablePaths() const
{
    QStringList paths;
    for (const QJsonObject &b : m_backends) {
        for (const QJsonValue &p : b.value(QStringLiteral("writable")).toArray())
            paths.append(p.toString());
        if (b.value(QStringLiteral("type")).toString() == QLatin1String("leds-class")) {
            const QString id = b.value(QStringLiteral("id")).toString();
            for (const Element &e : m_elements)
                if (e.backend == id && !e.led.isEmpty())
                    paths.append(QStringLiteral("/sys/class/leds/%1/brightness").arg(e.led));
        }
        if (b.value(QStringLiteral("type")).toString() == QLatin1String("sysfs-files")) {
            const QString id = b.value(QStringLiteral("id")).toString();
            for (const Element &e : m_elements)
                if (e.backend == id && !e.path.isEmpty())
                    paths.append(e.path);
        }
    }
    paths.removeDuplicates();
    return paths;
}

ElementList Description::resolve(const QJsonValue &target) const
{
    ElementList out;
    if (target.isArray()) {
        for (const QJsonValue &t : target.toArray())
            for (int i : resolve(t))
                if (!out.contains(i))
                    out.append(i);
        return out;
    }
    const QString name = target.toString();
    if (target.isUndefined() || target.isNull() || name == QLatin1String("all") || name == QLatin1String("*")) {
        for (const QString &g : m_groupOrder)
            out += m_groups.value(g);
        return out;
    }
    if (m_roles.contains(name))
        return resolve(m_roles.value(name));
    return m_groups.value(name);
}

QVector<ElementList> Description::resolveGroups(const QJsonValue &target) const
{
    QVector<ElementList> out;
    const QString name = target.toString();
    if (target.isUndefined() || target.isNull() || name == QLatin1String("all") || name == QLatin1String("*")) {
        for (const QString &g : m_groupOrder)
            if (m_groups.contains(g))
                out.append(m_groups.value(g));
    } else if (target.isString() && m_roles.contains(name)) {
        out = resolveGroups(m_roles.value(name));
    } else if (target.isArray()) {
        for (const QJsonValue &t : target.toArray())
            out += resolveGroups(t);
    } else if (m_groups.contains(name)) {
        out.append(m_groups.value(name));
    }
    return out;
}

} // namespace lightsd
