#pragma once
#include "detect.hpp"
#include <optional>

namespace geo {
struct Generalization {
    int target;
    // A line target keeps a point or direction. For point targets, an empty
    // operation means a free point or a named curve. A parallel or
    // perpendicular through C may take a nested line defined by A and B.
    string op;
    Ids args;
    bool nestedLine() const {
        return args.size()==3 && (op=="parallel_line" || op=="perpendicular_line");
    }
    bool holds(const Scene&,const Group&,const Ids& deps) const;
    string describe(const Scene& catalog,const Ids& global) const;
};

// Incidences belong to the trial. Which of them preserve a statement
// depends on its actual terms and the constructions needed to replay it.
class Generalizations {
    const Scene& g;
    vector<vector<const Group*>> through;
    mutable vector<optional<Ids>> curves;
public:
    Generalizations(const Scene&,const vector<Group>& groups);
    bool keep(const Group&,const Ids& deps,vector<Generalization>& found) const;
};
} // namespace geo
