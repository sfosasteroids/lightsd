// SPDX-License-Identifier: GPL-2.0-only
#include "effect.h"
#include "chaineffect.h"
#include "filleffect.h"
#include "frameseffect.h"
#include "holdeffect.h"
#include "metereffect.h"
#include "pulseeffect.h"
#include "randomeffect.h"
#include "rastereffect.h"
#include "sequenceeffect.h"
#include "sweepeffect.h"

#include <algorithm>
#include <cmath>

namespace lightsd {

std::unique_ptr<Effect> Effect::create(const Description &d, const QJsonValue &spec, QString *error)
{
    QJsonObject p = spec.toObject();
    if (spec.isString()) {
        if (!d.effects().contains(spec.toString())) {
            if (error)
                *error = QStringLiteral("unknown effect '%1'").arg(spec.toString());
            return nullptr;
        }
        p = d.effects().value(spec.toString()).toObject();
    }

    const QString type = p.value(QStringLiteral("type")).toString();
    if (type == QLatin1String("meter"))
        return std::make_unique<MeterEffect>(d, p);
    if (type == QLatin1String("sequence"))
        return std::make_unique<SequenceEffect>(d, p);
    if (type == QLatin1String("sweep"))
        return std::make_unique<SweepEffect>(d, p);
    if (type == QLatin1String("random"))
        return std::make_unique<RandomEffect>(d, p);
    if (type == QLatin1String("fill"))
        return std::make_unique<FillEffect>(d, p);
    if (type == QLatin1String("pulse"))
        return std::make_unique<PulseEffect>(d, p);
    if (type == QLatin1String("hold"))
        return std::make_unique<HoldEffect>(d, p);
    if (type == QLatin1String("frames"))
        return std::make_unique<FramesEffect>(d, p);
    if (type == QLatin1String("raster"))
        return std::make_unique<RasterEffect>(d, p);
    if (type == QLatin1String("chain"))
        return std::make_unique<ChainEffect>(d, p);
    if (error)
        *error = QStringLiteral("unknown effect type '%1'").arg(type);
    return nullptr;
}

double Effect::number(const QJsonObject &p, const char *key, double fallback)
{
    return p.value(QLatin1String(key)).toDouble(fallback);
}

double Effect::triangle(double phase)
{
    return std::max(0.0, 1.0 - std::abs(phase - 0.5) * 2.0);
}

// splitmix64: a small, well-distributed hash used as a seeded random source.
double Effect::unitRandom(std::uint64_t seed)
{
    std::uint64_t z = seed + 0x9e3779b97f4a7c15ULL;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    z ^= z >> 31;
    return double(z >> 11) / double(1ULL << 53);
}

double Effect::coordinate(const Element &e)
{
    return std::isnan(e.x) ? e.t : e.x;
}

} // namespace lightsd
