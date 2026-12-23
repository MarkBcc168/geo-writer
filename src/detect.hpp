#pragma once
#include "scene.hpp"

namespace geo {
enum Kind { Collinear, Cyclic, Direction, Length, Angle };
struct Group {
    Kind kind;
    vector<Ids> terms; // singleton points, segments or directed angles
    int split = 0; // first perpendicular term
    bool right = false;
    Ids points() const;
};
vector<Group> detect(const Scene&,const Ids&);
bool trueGoal(const Scene&,const Goal&);
} // namespace geo
