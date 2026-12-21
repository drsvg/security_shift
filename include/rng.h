#ifndef RNG_H
#define RNG_H

#include <random>
using namespace std;

class Random {
private:
    mt19937 engine;

public:
    Random(unsigned int seed);
    int next(int from, int to);  
};

unsigned int makeRandomSeed();

#endif
