#pragma once
#include "detect.hpp"

namespace geo {
// A frame uses one pair of base points as a horizontal axis.
class BashIndex {
    struct Entry {
        int depth=0,parameters=0;
        bool onAxis=false, aligned=false, nonlinear=false;
        bool center=false, bisector=false;
    };
    vector<vector<Entry>> frames;
public:
    explicit BashIndex(const Scene&);
    long long score(const Group&,const Ids& dependencies) const;
};
} // namespace geo
