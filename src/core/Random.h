#ifndef LABA6_RANDOM_H
#define LABA6_RANDOM_H

#include <cstdint>

namespace lab {

class Random {
public:
    explicit Random(std::uint32_t seed);

    double NextUnit();
    double NextRange(double low, double high);
    int NextInt(int low, int high);

private:
    std::uint32_t state_;
};

}

#endif
