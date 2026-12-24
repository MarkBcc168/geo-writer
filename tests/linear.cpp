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
    // Key-only reduction must agree even for negative coefficients at nonunit pivots.
    // Offsetting a reduced angle must retain the full proof bound.
    for (int n:{-20002,-3,0,1,2,20002}) {
        Row r{{1,-n},{2,n},{-1,1}};
        if (!n) r={{-1,1}};
        auto result=angle.reduce(r);
        assert(angle.normalForm(r)==result.remainder);
        add(result.remainder,-1,-1);
        add(r,-1,-1);
        assert(angle.valid(result)==angle.proves(r));
    }
    // A stronger later equation must survive a dependent doubled pivot.
    assert(angle.insert({{1,1},{2,-1}},2));
    assert(angle.proves({{1,1},{2,-1}}));
    Basis vectorSpace;
    vectorSpace.insert({{1,2},{2,-2}},1);
    assert(vectorSpace.proves({{1,1},{2,-1}}));
}
