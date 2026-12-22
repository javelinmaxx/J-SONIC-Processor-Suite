#pragma once
#include <cmath>

namespace displaySmoothing
{
// Elapsed seconds, independent of the editor's refresh rate.
inline float follow (float value, float target, float elapsed)
{
    if (!std::isfinite (target)) return value;
    if (elapsed <= 0 || !std::isfinite (value)) return target;
    return target + (value-target)*std::exp (-elapsed/.020f);
}
}
