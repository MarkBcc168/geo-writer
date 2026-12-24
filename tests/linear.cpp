#include "../src/linear.hpp"
#include <cassert>

int main() {
    using namespace geo;
    Basis angle;
    angle.bound=10000;
    angle.insert({{1,2},{2,-2}},1);
    assert(angle.proves({{1,2},{2,-2}}));
    assert(!angle.proves({{1,1},{2,-1}})); // cannot halve modulo pi
    assert(!angle.proves({{1,20002},{2,-20002}}));
    assert(angle.proves({{-1,2}}));
    assert(!angle.proves({{-1,1}}));
    // A stronger later equation must survive a dependent doubled pivot.
    assert(angle.insert({{1,1},{2,-1}},2));
    assert(angle.proves({{1,1},{2,-1}}));
    Basis vectorSpace;
    vectorSpace.insert({{1,2},{2,-2}},1);
    assert(vectorSpace.proves({{1,1},{2,-1}}));
}
