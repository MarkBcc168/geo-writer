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

// At P the tangent to PAC has direction PA + PC - AC (mod 180).
// Match the two secants first. Their directions cancel, so tangency
// and parallel chords imply each other using separate small witnesses.
int Prover::chordContact(int a,int b,int p,int proof) {
    struct Secant { int x,y,reason; };
    vector<Secant> rays;
    auto& left=circles.at(a).members;
    auto& right=circles.at(b).members;
    if (left.size()<3 || right.size()<3) return proof;
    for (auto [x,ix]:left) if (x!=p) for (auto [y,iy]:right) if (y!=p && y!=x) {
        if (!trueGoal(g,{"collinear",{x,p,y}})) continue;
        int why=check(angles,turn({x,p,y}),"common secant");
        if (!why) continue;
        for (auto [u,v,other]:rays) {
            if (x==u || y==v || x==v || y==u) continue;
            auto key=pair{line(x,u),line(y,v)};
            if (key.first>key.second) swap(key.first,key.second);
            auto prior=chordParallels.find(key);
            if (proof && prior!=chordParallels.end()) continue;
            Ids premises{left.at(p),right.at(p),ix,iy,left.at(u),right.at(v),why,other};
            if (!proof) {
                int parallel=prior!=chordParallels.end()?prior->second:
                    check(angles,{{key.first,1},{key.second,-1}},"parallel chords");
                if (!parallel) continue;
                premises.push_back(parallel);
                proof=step("parallel chords give tangency at "+g.obj[p].name,move(premises));
            } else {
                premises.push_back(proof);
                int id=step("tangent circles cut parallel chords",move(premises));
                chordParallels[key]=id;
                fact("parallel",{x,u,y,v},id);
            }
        }
        rays.push_back({x,y,why});
    }
    return proof;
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
    if (!straight) proof=chordContact(a,b,p,proof);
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

// Keep alternate anchors available even when the cyclic search is off.
// Samples only shortlist candidates. The angle certificate and the
// three defining memberships establish the actual incidence.
void Prover::recoverIncidences() {
    for (auto [p,k]:missingMembers) {
        auto& members=circles.at(k).members;
        if (members.contains(p)) continue;
        auto& v=g.obj[k].args;
        if (int why=cyclic({v[0],v[1],v[2],p}))
            fact("member",{p,k},step("inscribed angles on the same circle",
                {why,members.at(v[0]),members.at(v[1]),members.at(v[2])}));
    }
    // An incircle side may have been interned as a different line.
    // Its endpoints must both have certified incidence.
    for (int k:incircles) {
        const auto& v=g.obj[k].args;
        for (int i=0;i<3;i++) {
            int a=v[i],b=v[(i+1)%3];
            for (int l:linesThrough[a]) {
                if (contacts.contains({l,k}) || !onReason.contains({b,l})) continue;
                fact("contact",{l,k},step("incircle touches its side",
                     {step(g.definition(k)),onReason.at({a,l}),onReason.at({b,l})}));
            }
        }
    }
}

// Only join objects with proved incidences. This works in proof mode
// without running discovery, and respects the current dependency scope.
void Prover::propagateTangencies() {
    recoverIncidences();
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

vector<array<int,3>> Prover::markedTangencies() const {
    vector<array<int,3>> result;
    for (auto& [pair,contact]:circleContacts)
        result.push_back({contact.point,pair.first,pair.second});
    for (auto& [k,c]:circles) for (auto [l,p,reason]:c.tangents)
        result.push_back({p,l,k});
    return result;
}

int Prover::proveTangency(const Goal& goal) {
    int a=goal.ids[0],b=goal.ids[1];
    if (goal.kind=="tangent_line") {
        if (auto it=contacts.find({a,b});it!=contacts.end()) return it->second;
        if (circles.contains(b)) for (auto [j,p,id]:circles.at(b).tangents)
            if (j==a) return id;
        return 0;
    }
    if (auto proof=unmarked.find(minmax(a,b));proof!=unmarked.end()) return proof->second;
    auto it=circleContacts.find(minmax(a,b));
    return it==circleContacts.end()?0:it->second.reason;
}
} // namespace geo
