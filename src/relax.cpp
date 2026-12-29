#include "generalize.hpp"

namespace geo {
namespace {
// Use fixed anchors throughout a displayed family. Rediscovering a subset
// of the terms or an equivalent claim would not check the whole statement.
bool stillHolds(const Scene& replay,const Group& group,const Ids& local) {
    const auto& terms=group.terms;
    if (group.kind==Collinear || group.kind==Cyclic) {
        int anchors=group.kind==Collinear?2:3;
        Goal goal{group.kind==Collinear?"collinear":"cyclic",{}};
        for (auto& term:terms) {
            goal.ids.push_back(local[term[0]]);
            if (int(goal.ids.size())<=anchors) continue;
            if (!trueGoal(replay,goal)) return false;
            goal.ids.pop_back();
        }
        return true;
    }
    if (tangency(group.kind))
        return trueGoal(replay,{group.kind==TangentLine?"tangent_line":"tangent_circle",
                                {local[terms[0][0]],local[terms[1][0]]}});
    Goal goal{group.kind==Angle?"angle":"equal",{}};
    for (int j:terms.front()) goal.ids.push_back(local[j]);
    for (int i=1;i<int(terms.size());i++) {
        if (group.kind==Direction)
            goal.kind=group.split && i>=group.split?"perpendicular":"parallel";
        for (int j:terms[i]) goal.ids.push_back(local[j]);
        if (!trueGoal(replay,goal)) return false;
        goal.ids.resize(terms.front().size());
    }
    if (group.right) {
        auto& a=terms.front();
        return trueGoal(replay,{"perpendicular",{local[a[0]],local[a[1]],local[a[1]],local[a[2]]}});
    }
    return true;
}
} // namespace

bool Generalization::holds(const Scene& g,const Group& group,const Ids& deps) const {
    // A separate stream keeps searches reproducible regardless of filtering.
    Scene replay({},0);
    replay.rng=g.rng;
    replay.obj.reserve(deps.size()+args.size()+2);
    Ids local(g.obj.size(),-1),changed;
    auto keep=[&](int i) {
        local[i]=replay.obj.size();
        replay.obj.push_back(g.obj[i]);
    };
    // A descendant has at least one parent without a frozen value. Ignore
    // unrelated trial objects even if their definitions would become invalid.
    for (int i:deps) {
        if (i==point || ranges::any_of(g.obj[i].args,[&](int j){return local[j]<0;}))
            changed.push_back(i);
        else keep(i);
    }
    try {
        Ids curve;
        for (int j:args) {
            if (local[j]<0) keep(j);
            curve.push_back(local[j]);
        }
        if (nestedLine())
            curve={curve[0],replay.add("line",{curve[1],curve[2]})};
        if (!op.empty()) curve={replay.add(op,curve)};

        // Retain Scene::add's incidence checks, especially for antipodes,
        // tangents and second intersections whose known point may have moved.
        for (int i:changed) {
            auto& o=g.obj[i];
            local[i]=replay.obj.size();
            if (i==point) {
                replay.variable(o.name,curve);
                continue;
            }
            Ids parents;
            for (int j:o.args) parents.push_back(local[j]);
            if (o.op=="point") replay.variable(o.name,parents);
            else if (replay.add(o.op,parents,o.name)!=local[i]) return false;
        }
        return stillHolds(replay,group,local);
    } catch (Invalid&) { return false; }
}
} // namespace geo
