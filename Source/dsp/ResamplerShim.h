#pragma once
// Der Resampler aus AudioDSPTools stammt aus iPlug2 und erwartet zwei Definitionen
// von dort. Wir stellen sie hier bereit, statt iPlug2 einzubinden.
namespace iplug
{
static constexpr double PI = 3.141592653589793238;
}
#ifndef DEFAULT_BLOCK_SIZE
 #define DEFAULT_BLOCK_SIZE 1024
#endif
#include "ResamplingContainer/ResamplingContainer.h"
