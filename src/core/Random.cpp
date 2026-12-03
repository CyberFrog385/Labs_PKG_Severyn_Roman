#include "core/Random.h"

namespace lab {

Random::Random(std::uint32_t seed) : state_(seed == 0 ? 2463534242u : seed) {}

double Random::NextUnit() {
    state_ ^= state_ << 13;
    state_ ^= state_ >> 17;
    state_ ^= state_ << 5;
    return static_cast<double>(state_) / 4294967296.0;
}

double Random::NextRange(double low, double high) {
    return low + (high - low) * NextUnit();
}

int Random::NextInt(int low, int high) {
    const int span = high - low + 1;
    int value = low + static_cast<int>(NextUnit() * span);
    if (value > high) {
        value = high;
    }
    return value;
}

}
