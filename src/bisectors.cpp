#include "prover.hpp"

namespace geo {
// Two bisected angles may already be equal even when their rays have
// different names. Their halves then agree up to a right angle. Keep the
// branch choice explicit and local to actual bisectors, never divide an
// arbitrary linear combination of direction equations by two.
void Prover::compareBisectors() {
    struct Half { Row full,half; int reason; };
    map<Row,Half> seen;
    auto compare=[&](Row full,Row half,int reason) {
        auto key=angles.normalForm(full);
        if (key.contains(-1)) {
            if (key[-1]%2) key[-1]=1;
            else key.erase(-1);
        }
        auto [it,fresh]=seen.try_emplace(move(key));
        if (fresh) {
            it->second={move(full),move(half),reason};
            return;
        }
        const auto& ref=it->second;
        auto r=difference(half,ref.half);
        // The constant (-1) is never a pivot. Both branches use the
        // same elimination and witness, differing only by a right angle.
        auto reduced=angles.reduce(r);
        if (angles.valid(reduced)) return;
        add(reduced.remainder,-1,-1);
        if (angles.valid(reduced)) return;
        int id=check(angles,difference(full,ref.full),"matching parent directions");
        if (!id) return;
        int branch=-1;
        for (int s=0;s<samples;s++) {
            double offset=0;
            for (auto [l,c]:r) {
                if (l<size) { offset+=c*arg(g.obj[l].value[s].d); continue; }
                auto p=ends(l);
                offset+=c*arg(g.p(p[1],s)-g.p(p[0],s));
            }
            int sign=close(sin(offset))?0:close(cos(offset))?1:-1;
            if (sign<0 || (s && sign!=branch)) return;
            branch=sign;
        }
        add(r,-1,-branch);
        equation(angles,r,step(branch?"bisectors: perpendicular branch (sampled)":
            "bisectors: equal branch (sampled)",{ref.reason,reason,id}));
    };
    // The difference of two bisectors through a common vertex is
    // itself a half-angle when a common arm cancels.
    map<int,vector<Half>> atVertex;
    // Condense repeated names only after proving the directions equal.
    // In a dense diagram one geometric bisector can have many labels
    // on each of its three rays. Keep the substitution witnesses.
    map<int,pair<int,int>> aliases;
    map<Row,int> directions;
    auto canonical=[&](int l) {
        auto [it,fresh]=aliases.try_emplace(l,l,0);
        if (fresh) {
            Row key=angles.normalForm({{l,1}});
            if (key.contains(-1)) {
                if (key[-1]%2) key[-1]=1;
                else key.erase(-1);
            }
            int rep=directions.try_emplace(move(key),l).first->second;
            if (rep!=l) {
                int why=check(angles,{{l,1},{rep,-1}},"same direction for bisector");
                if (why) it->second={rep,why};
            }
        }
        return it->second;
    };
    map<int,set<int>> rays;
    map<array<int,4>,int> unique;
    for (auto& [v,id]:bisectors) {
        auto [a,i]=canonical(line(v[0],v[1]));
        auto [b,j]=canonical(line(v[2],v[1]));
        auto [h,k]=canonical(g.obj[v[3]].type=='L'?v[3]:line(v[1],v[3]));
        if (a>b) swap(a,b);
        auto [it,fresh]=unique.try_emplace(array{v[1],a,b,h},id);
        if (!fresh) continue;
        if (g.opt.proof && (i || j || k)) {
            Ids parents{id};
            for (int why:{i,j,k}) if (why) parents.push_back(why);
            it->second=step("substitute proved directions",parents);
        }
        rays[v[1]].insert(a);
        rays[v[1]].insert(b);
    }
    for (auto& [key,reason]:unique) {
        auto [vertex,a,b,h]=key;
        Row full{{a,1},{b,1}},half{{h,1}};
        compare(full,half,reason);
        for (auto& prev:atVertex[vertex]) {
            auto r=difference(full,prev.full),t=difference(half,prev.half);
            if (t.empty() || r.size()>2) continue;
            int why=step("difference of bisectors",{reason,prev.reason});
            compare(r,t,why);
            compare(difference(prev.full,full),difference(prev.half,half),why);
        }
        atVertex[vertex].push_back({full,half,reason});
        for (int l:rays[vertex]) {
            if (l==h) continue;
            // Only compare to recognized half-angles or their reverses.
            Row r=full,t=half;
            add(r,l,-2); add(t,l,-1);
            compare(r,t,reason);
            if (l==a || l==b) continue;
            for (auto& [_,c]:r) c=-c;
            for (auto& [_,c]:t) c=-c;
            compare(r,t,reason);
        }
    }
}
} // namespace geo
