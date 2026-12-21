#include "rng.h"
using namespace std;

Random::Random(unsigned int seed) : engine(seed) {
}

int Random::next(int from, int to) {
    unsigned int range = static_cast<unsigned int>(to - from + 1);
    return from + static_cast<int>(engine() % range);
}

unsigned int makeRandomSeed() {
    random_device device;
    return device() % 999999999u + 1;
}
