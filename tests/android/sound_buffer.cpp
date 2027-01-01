#include "../../driver/common/sound.hpp"

using namespace sound;
static_assert(minimum_buffer(kRate, 0) == 200000);
static_assert(minimum_buffer(44100, 0) == 220000);
static_assert(minimum_buffer(kRate, kPeriod) == 300000);
static_assert(minimum_buffer(44100, kPeriod * 2) == 420000);
static_assert(minimum_buffer(kRate, kMostCushion) == 500000);
static_assert(minimum_buffer(44100, ~0u) == 500000);
int main() {}
