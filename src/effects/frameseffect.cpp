// SPDX-License-Identifier: GPL-2.0-only
#include "frameseffect.h"

#include <QFile>
#include <QFileInfo>
#include <QTextStream>

namespace lightsd {

FramesEffect::FramesEffect(const Description &d, const QJsonObject &p)
    : Effect(d)
    , m_fps(number(p, "fps", 25))
    , m_scale(number(p, "scale", 1.0))
{
    QString path = p.value(QStringLiteral("file")).toString();
    if (!path.startsWith(QLatin1Char('/')))
        path = QFileInfo(d.path()).absolutePath() + QLatin1Char('/') + path;

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qWarning("lightsd: frames %s: %s", qPrintable(path), qPrintable(file.errorString()));
        return;
    }
    QTextStream in(&file);
    bool header = true;
    while (!in.atEnd()) {
        const QString line = in.readLine().trimmed();
        if (line.isEmpty() || line.startsWith(QLatin1Char('#')))
            continue;
        const QStringList cells = line.split(QLatin1Char(','));
        if (header) {
            for (const QString &name : cells) {
                ElementList els;
                for (int i = 0; i < d.elements().size(); ++i)
                    if (d.elements()[i].id == name.trimmed())
                        els.append(i);
                m_columns.append(els.isEmpty() ? d.resolve(name.trimmed()) : els);
            }
            header = false;
            continue;
        }
        QVector<double> frame;
        for (const QString &c : cells)
            frame.append(c.trimmed().toDouble());
        m_frames.append(frame);
    }
}

bool FramesEffect::render(double t, const Context &, Frame &out) const
{
    const int index = int(t * m_fps);
    if (index >= m_frames.size())
        return false;
    const QVector<double> &frame = m_frames[index];
    for (int c = 0; c < m_columns.size() && c < frame.size(); ++c)
        for (int i : m_columns[c])
            out.insert(i, frame[c] / m_scale);
    return true;
}

} // namespace lightsd
