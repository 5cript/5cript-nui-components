#pragma once

#include <algorithm>
#include <cmath>

namespace ScriptNuiComponents
{
    /**
     * @brief Maps the positions 0..steps of a slider onto the values minimum..maximum on a logarithmic scale,
     * so every step multiplies the value by the same factor.
     *
     * The slider itself stays linear in its positions: give it `.min = 0`, `.max = steps` (or `steps + 1` for
     * one stop past the scale like "no limit") and convert with valueAt() and positionOf().
     */
    struct LogarithmicSliderScale
    {
        /** @brief Value at position 0, greater than 0. */
        double minimum = 1.0;

        /** @brief Value at position steps, greater than minimum. */
        double maximum = 100.0;

        /** @brief Number of steps between minimum and maximum, at least 1. */
        int steps = 100;

        /**
         * @brief The value at a position. Positions outside 0..steps count as the nearest end.
         */
        double valueAt(int position) const
        {
            const double fraction = static_cast<double>(std::clamp(position, 0, steps)) / steps;
            return minimum * std::pow(maximum / minimum, fraction);
        }

        /**
         * @brief The position nearest to a value. Values outside minimum..maximum count as the nearest end.
         */
        int positionOf(double value) const
        {
            const double clamped = std::clamp(value, minimum, maximum);
            const double fraction = std::log(clamped / minimum) / std::log(maximum / minimum);
            return static_cast<int>(std::lround(fraction * steps));
        }
    };
}
