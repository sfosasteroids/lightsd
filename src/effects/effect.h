// SPDX-License-Identifier: GPL-2.0-only
// lightsd: effects draw on abstract element coordinates, never on hardware
// indices, so the same effect works on any description. Each generator has a
// defined fallback for small layouts.
#pragma once

#include "description.h"

#include <QHash>
#include <QJsonObject>
#include <QJsonValue>

#include <cstdint>
#include <memory>

namespace lightsd {

// Element index -> value 0..1. Elements not present are off.
using Frame = QHash<int, double>;

struct Context
{
    double level = 0.0;   // battery level 0..1 (meter effects)
    int cycle = 0;        // loop count of an enclosing chain
};

class Effect
{
public:
    explicit Effect(const Description &d) : m_d(d) {}
    virtual ~Effect() = default;

    // Renders time t (seconds since start). Returns false when finished.
    virtual bool render(double t, const Context &ctx, Frame &out) const = 0;

    // spec: an effect name from the description or an inline object.
    static std::unique_ptr<Effect> create(const Description &d, const QJsonValue &spec, QString *error = nullptr);

protected:
    static double number(const QJsonObject &p, const char *key, double fallback);
    static double triangle(double phase);       // 0 -> 1 -> 0 over phase 0..1
    static double unitRandom(std::uint64_t seed); // deterministic, 0..1
    static double coordinate(const Element &e); // x if known, else t

    const Description &m_d;
};

} // namespace lightsd
