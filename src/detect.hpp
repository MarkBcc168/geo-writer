#pragma once
#include "scene.hpp"
#include <limits>

namespace geo {
// In particular, size_t may be only 32 bits in the browser.
inline size_t pairSlots(size_t n) {
    if (n && n>numeric_limits<size_t>::max()/n)
        throw length_error("point table exceeds addressable memory");
    return n*n;
}
enum Kind { Collinear, Cyclic, Direction, Length, Angle, TangentLine, TangentCircle };
inline bool tangency(Kind kind) { return kind==TangentLine || kind==TangentCircle; }
inline Point squaredDirection(Point d) { return d*d/norm(d); }
struct Group {
    Kind kind;
    vector<Ids> terms; // singleton object IDs, segments or directed angles
    int split = 0; // first perpendicular term
    bool right = false;
    Ids points() const;
};
vector<Group> detect(const Scene&,const Ids&);
// Append only verified implicit helpers, after generation and simplification.
// For a single new point, restrict mixed search to new implicit curves.
vector<Group> findTangencies(Scene&,const vector<Group>&,int added=-1);
bool touches(const Shape&,const Shape&,bool line);
bool trueGoal(const Scene&,const Goal&);
} // namespace geo
