// SPDX-License-Identifier: GPL-2.0-only
// Steps played one after another, each for its "duration" (or until it
// ends); "loop" repeats the chain and counts cycles in the context.
#pragma once

#include "effect.h"

#include <vector>

namespace lightsd {

class ChainEffect : public Effect
{
public:
    ChainEffect(const Description &d, const QJsonObject &p);
    bool render(double t, const Context &ctx, Frame &out) const override;

private:
    struct Step
    {
        std::unique_ptr<Effect> effect;
        double duration = -1.0;   // < 0: until the step ends by itself
    };
    std::vector<Step> m_steps;
    double m_total = 0.0;
    bool m_loop;
};

} // namespace lightsd
