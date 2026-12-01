#pragma once

#include <cmath>
#include <cstdint>
#include <optional>

namespace xr_time_math {

inline std::optional<int64_t> absolute(double seconds)
{
    if (!std::isfinite(seconds))
        return {};
    const long double nanoseconds = static_cast<long double>(seconds) * 1000000000.L;
    // The exclusive power-of-two limit is exact even when long double is 64-bit.
    if (nanoseconds < 1.L || nanoseconds >= 9223372036854775808.L)
        return {};
    return static_cast<int64_t>(nanoseconds);
}

inline std::optional<int64_t> relative(int64_t now, double seconds)
{
    if (now <= 0 || !std::isfinite(seconds))
        return {};
    const long double nanoseconds = static_cast<long double>(now)
        + static_cast<long double>(seconds) * 1000000000.L;
    if (nanoseconds < 1.L || nanoseconds >= 9223372036854775808.L)
        return {};
    return static_cast<int64_t>(nanoseconds);
}

} // namespace xr_time_math
