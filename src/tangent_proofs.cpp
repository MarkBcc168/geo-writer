#include "prover.hpp"

namespace geo {
// Every expression represents the same direction modulo 180 degrees.
// Keep its certificate separate so a proof cites only the premises it uses.
vector<Prover::TangentDirection> Prover::tangentDirections(int curve,int p) const {
    if (g.obj[curve].type=='L')
        return {{{{curve,1}},{onReason.at({p,curve})}}};
    const auto& c=circles.at(curve);
    int member=c.members.at(p);
    vector<TangentDirection> result;
    auto radius=[&](int other,int why) {
        result.push_back({{{line(p,other),1},{-1,1}},{member,why}});
    };
    if (c.center>=0 && c.center!=p) radius(c.center,c.centerReason);
    for (auto [a,b,id]:c.diameters)
        if (a==p || b==p) radius(a==p?b:a,id);
    for (auto [l,x,id]:c.tangents)
        if (x==p) result.push_back({{{l,1}},{member,id}});
    for (auto [x,ix]:c.members) if (x!=p)
        for (auto [y,iy]:c.members) if (y>x && y!=p)
            result.push_back({{{line(p,x),1},{line(p,y),1},{line(x,y),-1}},{member,ix,iy}});
    return result;
}

void Prover::compareTangents(int a,int b,int p) {
    bool straight=g.obj[a].type=='L';
    if (straight && known.contains({"tangent",{a,b,p}})) return;
    // Reject secants cheaply. The numerical test cannot create a premise.
    if (!trueGoal(g,{straight?"tangent_line":"tangent_circle",{a,b}})) return;
    auto left=tangentDirections(a,p),right=tangentDirections(b,p);
    if (left.empty() || right.empty()) return;
    auto justify=[&](int why,const TangentDirection& x,const TangentDirection& y,string label) {
        Ids proof{why};
        proof.insert(proof.end(),x.reasons.begin(),x.reasons.end());
        proof.insert(proof.end(),y.reasons.begin(),y.reasons.end());
        return step(move(label),move(proof));
    };
    int proof=0;
    if (auto it=circleContacts.find({a,b});it!=circleContacts.end()) {
        if (it->second.point!=p) return;
        proof=it->second.reason;
    }
    if (!proof) {
        for (auto& x:left) {
            for (auto& y:right) {
                int id=check(angles,difference(x.row,y.row),"equal tangent directions");
                if (!id) continue;
                proof=justify(id,x,y,g.format(straight?"tangent_line":"tangent_circle",{a,b})+
                                      " at "+g.obj[p].name);
                break;
            }
            if (proof) break;
        }
    }
    if (!proof) return;
    if (straight) {
        // Reuse the ordinary alternate-segment, radius and center rules.
        fact("tangent",{a,b,p},proof);
        return;
    }
    fact("touching",{a,b,p},proof);
    // A single shared direction suffices. Link each new description to
    // it, including centers and members discovered in later rounds.
    auto link=[&](const TangentDirection& x,const TangentDirection& y) {
        auto r=difference(x.row,y.row);
        if (!angles.proves(r))
            equation(angles,r,justify(proof,x,y,"common tangent at "+g.obj[p].name));
    };
    for (auto& x:left) link(x,right.front());
    for (auto& y:right) link(left.front(),y);
}

// Only join objects with proved incidences. This works in proof mode
// without running discovery, and respects the current dependency scope.
void Prover::propagateTangencies() {
    map<int,Ids> through;
    for (auto& [k,c]:circles) for (auto [p,id]:c.members) {
        for (int j:through[p]) compareTangents(j,k,p);
        through[p].push_back(k);
    }
    for (auto& [key,id]:onReason) {
        auto [p,l]=key;
        if (auto it=through.find(p);it!=through.end())
            for (int k:it->second) compareTangents(l,k,p);
    }
}

int Prover::proveTangency(const Goal& goal) {
    int a=goal.ids[0],b=goal.ids[1];
    if (goal.kind=="tangent_line") {
        auto& l=g.obj[a];
        auto& w=g.obj[b];
        if (l.op=="line" && w.op=="incircle" &&
            ranges::all_of(l.args,[&](int i){return ranges::find(w.args,i)!=w.args.end();}))
            return step("incircle touches its side",{step(g.definition(a)),step(g.definition(b))});
        if (circles.contains(b)) for (auto [j,p,id]:circles.at(b).tangents)
            if (j==a) return id;
        return 0;
    }
    auto it=circleContacts.find(minmax(a,b));
    return it==circleContacts.end()?0:it->second.reason;
}
} // namespace geo
