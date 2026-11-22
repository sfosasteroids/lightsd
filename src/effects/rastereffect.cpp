// SPDX-License-Identifier: GPL-2.0-only
#include "rastereffect.h"

#include <QJsonArray>

#include <algorithm>
#include <cmath>

namespace lightsd {

namespace {
// 3x5 pixel font, rows separated by ','.
const char *glyph(QChar c)
{
    switch (c.toLatin1()) {
    case '0': return "###,#.#,#.#,#.#,###";
    case '1': return ".#.,##.,.#.,.#.,###";
    case '2': return "###,..#,###,#..,###";
    case '3': return "###,..#,.##,..#,###";
    case '4': return "#.#,#.#,###,..#,..#";
    case '5': return "###,#..,###,..#,###";
    case '6': return "###,#..,###,#.#,###";
    case '7': return "###,..#,.#.,.#.,.#.";
    case '8': return "###,#.#,###,#.#,###";
    case '9': return "###,#.#,###,..#,###";
    case '%': return "#.#,..#,.#.,#..,#.#";
    default:  return "...,...,...,...,...";
    }
}
} // namespace

RasterEffect::RasterEffect(const Description &d, const QJsonObject &p)
    : Effect(d)
    , m_text(p.value(QStringLiteral("text")).toString(QStringLiteral("{level}")))
{
    for (const QJsonValue &row : p.value(QStringLiteral("image")).toArray())
        m_image.append(row.toString());
}

QStringList RasterEffect::bitmap(const Context &ctx) const
{
    if (!m_image.isEmpty())
        return m_image;
    QString text = m_text;
    text.replace(QStringLiteral("{level}"), QString::number(int(std::lround(ctx.level * 100))));
    QStringList rows;
    for (int r = 0; r < 5; ++r)
        rows.append(QString());
    for (int k = 0; k < text.size(); ++k) {
        const QStringList g = QString::fromLatin1(glyph(text.at(k))).split(QLatin1Char(','));
        for (int r = 0; r < 5; ++r)
            rows[r] += (k ? QStringLiteral(".") : QString()) + g.at(r);
    }
    return rows;
}

bool RasterEffect::render(double, const Context &ctx, Frame &out) const
{
    const MatrixInfo *m = m_d.matrix();
    if (!m)
        return true;
    const QStringList rows = bitmap(ctx);
    int width = 0;
    for (const QString &r : rows)
        width = std::max(width, r.size());
    const int ox = (m->width - width) / 2;
    const int oy = (m->height - rows.size()) / 2;
    for (int i : m_d.group(m->group)) {
        const Element &e = m_d.elements()[i];
        const int bc = int(e.x * m->width) - ox;
        const int br = int(e.y * m->height) - oy;
        const bool on = br >= 0 && br < rows.size() && bc >= 0 && bc < rows[br].size()
                     && rows[br].at(bc) == QLatin1Char('#');
        out.insert(i, on ? 1.0 : 0.0);
    }
    return true;
}

} // namespace lightsd
