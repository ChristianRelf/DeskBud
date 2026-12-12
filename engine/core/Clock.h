#pragma once

#include <chrono>

namespace deskbud {

// Seconds from an arbitrary fixed point. Shared by input and simulation so their times compare.
[[nodiscard]] inline double monotonicSeconds()
{
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

} // namespace deskbud
