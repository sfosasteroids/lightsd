// SPDX-License-Identifier: GPL-2.0-only
// lightsd: output stage. Per element and frame:
//   v = (value x brightness x scale) ^ gamma, then max(v, min), quantised to
//   the element's levels; unchanged frames are skipped and each backend is
//   limited to its max_fps.
#pragma once

#include "backend.h"
#include "effects/effect.h"

#include <QElapsedTimer>

#include <memory>
#include <vector>

namespace lightsd {

class Output
{
public:
    explicit Output(Description &d);
    bool init(QString *error);

    // brightness: 0..1 user setting.
    void show(const Frame &frame, double brightness);
    void clear() { show({}, 0.0); }

private:
    struct Target
    {
        std::unique_ptr<Backend> backend;
        Levels last;
        qint64 lastCommitMs = -1000000;
        bool hasLast = false;
    };

    Description &m_d;
    std::vector<Target> m_targets;
    QElapsedTimer m_clock;
    bool m_warned = false;
};

} // namespace lightsd
