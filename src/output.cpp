// SPDX-License-Identifier: GPL-2.0-only
#include "output.h"

#include <algorithm>
#include <cmath>

namespace lightsd {

Output::Output(Description &d)
    : m_d(d)
{
    m_clock.start();
}

bool Output::init(QString *error)
{
    for (const QJsonObject &spec : m_d.backends()) {
        Target target;
        target.backend = Backend::create(spec, m_d, error);
        if (!target.backend)
            return false;
        m_targets.push_back(std::move(target));
    }
    return true;
}

void Output::show(const Frame &frame, double brightness)
{
    const auto &elements = m_d.elements();
    const qint64 now = m_clock.elapsed();

    for (Target &target : m_targets) {
        Levels levels;
        bool lit = false;
        for (int i : target.backend->elements()) {
            const Element &e = elements[i];
            double v = std::clamp(frame.value(i, 0.0), 0.0, 1.0);
            int level = 0;
            if (v > 0.0) {
                v = std::pow(v * brightness * e.scale, e.gamma);
                v = std::max(v, e.min);
                const int top = e.levels - 1;
                level = top == 1 ? (v >= 0.5 ? 1 : 0) : std::max(1, int(std::lround(v * top)));
            }
            levels.insert(i, level);
            lit = lit || level > 0;
        }

        if (target.hasLast && levels == target.last)
            continue;
        // Rate limit while lit; going dark is never delayed.
        if (lit && now - target.lastCommitMs < 1000 / std::max(1, target.backend->maxFps()))
            continue;

        QString error;
        if (target.backend->commit(m_d, levels, &error)) {
            target.last = levels;
            target.hasLast = true;
            target.lastCommitMs = now;
            m_warned = false;
        } else if (!m_warned) {
            qWarning("lightsd: backend %s: %s (retrying)", qPrintable(target.backend->id()), qPrintable(error));
            m_warned = true;
        }
    }
}

} // namespace lightsd
