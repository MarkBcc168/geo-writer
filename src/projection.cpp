#include "prover.hpp"

namespace geo {
void Prover::project() {
    // Group only directions proved parallel or perpendicular. An observed
    // numerical match must never serve as a projection premise.
    map<Row,Ids> buckets;
    for (auto& [pivot,row]:angles.rows) {
        Row key=angles.reduce({{pivot,1}}).remainder;
        key.erase(-1);
        buckets[key].push_back(pivot);
    }
    for (auto& p:projections) {
        auto key=angles.reduce({{p.axis,1}}).remainder;
        key.erase(-1);
        buckets[key].push_back(p.axis);
    }
    for (auto& [key,axes]:buckets) {
        if (key.size()==1 && key.begin()->second==1) axes.push_back(key.begin()->first);
        ranges::sort(axes);
        axes.erase(unique(axes.begin(),axes.end()),axes.end());
        if (axes.size()<2) continue;
        int l=axes.front();
        array<Basis,2> coords{affine,affine};
        array<Ids,2> anchors;
        auto direction=[&](int j,int parity) {
            Row r;
            add(r,l,1); add(r,j,-1); add(r,-1,-parity);
            return check(angles,r,"projection frame "+variable(l,true)+" vs "+variable(j,true)+
                         (parity?" perpendicular":" parallel"));
        };
        for (int j:axes) for (int parity:{0,1}) {
            int why=direction(j,parity);
            if (!why) continue;
            for (auto& p:projections) if (p.axis==j) {
                int reason=g.opt.proof?step("change projection frame",{why,p.reason}):1;
                coords[parity].insert(p.row,reason);
            }
            if (j>=size) {
                auto ab=ends(j);
                int reason=g.opt.proof?step("equal projected coordinates of "+variable(j,true),{why}):1;
                coords[1-parity].insert({{ab[0],1},{ab[1],-1}},reason);
            } else anchors[parity].push_back(j);
            break;
        }
        for (int k:{0,1}) {
            map<Row,Ids> classes;
            for (int i:pts) classes[coords[k].reduce({{i,1}}).remainder].push_back(i);
            for (auto& [_,ids]:classes) if (ids.size()>1) {
                for (int a:ids) for (int b:ids) if (a<b) {
                    Row r;
                    add(r,line(a,b),1); add(r,l,-1); add(r,-1,k-1);
                    if (!angles.proves(r))
                        equation(angles,r,check(coords[k],{{a,1},{b,-1}},"same projection"));
                    for (int axis:anchors[1-k]) {
                        if (!onReason.contains({a,axis}) && !onReason.contains({b,axis})) continue;
                        int x=onReason.contains({a,axis})?a:b,y=x==a?b:a;
                        if (onReason.contains({y,axis})) continue;
                        int why=check(coords[k],{{x,1},{y,-1}},"same projection");
                        fact("on",{y,axis},step("line through known point",
                             {why,onReason.at({x,axis}),direction(axis,1-k)}));
                    }
                }
            }
        }
        // A relation true on both axes is a vector relation. Test the
        // potential midpoints identified by equal numerical distances.
        for (auto& group:groups) if (group.kind==Length)
            for (auto& u:group.terms) if (included(u)) for (auto& v:group.terms)
                if (u<v && included(v)) for (int m:u) if (v[0]==m || v[1]==m) {
                    int a=u[0]==m?u[1]:u[0],b=v[0]==m?v[1]:v[0];
                    Row r=relation("midpoint",{m,a,b});
                    if (!affine.proves(r) && coords[0].proves(r) && coords[1].proves(r))
                        fact("mid",{m,a,b},step("both projections",
                            {check(coords[0],r,"x midpoint"),check(coords[1],r,"y midpoint")}));
                }
    }
}
} // namespace geo
