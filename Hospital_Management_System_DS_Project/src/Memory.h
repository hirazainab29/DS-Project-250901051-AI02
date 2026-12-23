#pragma once
#include <cstddef>

// Temporary safe mode: disable custom memory allocation tracking.
static size_t liveBytes = 0;
static size_t peakBytes = 0;