// SPDX-License-Identifier: GPL-2.0-only
// Matrix content: "text" in a 3x5 font ("{level}" becomes the battery level
// in percent) or "image" (rows of '#' and '.'), centred on the matrix and
// sampled onto elements by their x/y. Draws nothing without a matrix.
#pragma once

#include "effect.h"

#include <QStringList>

namespace lightsd {

class RasterEffect : public Effect
{
public:
    RasterEffect(const Description &d, const QJsonObject &p);
    bool render(double t, const Context &ctx, Frame &out) const override;

private:
    QStringList bitmap(const Context &ctx) const;

    QStringList m_image;
    QString m_text;
};

} // namespace lightsd
