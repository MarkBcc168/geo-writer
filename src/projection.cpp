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
        // Equal absolute components on both axes certify equal length.
        // Matching signs also give a vector identity, opposite signs a
        // reflection in the axis. Use samples only to shortlist segments.
        for (auto& group:groups) if (group.kind==Length)
            for (auto& u:group.terms) if (included(u)) for (auto& v:group.terms)
                if (u<v && included(v)) {
                    int a=u[0],b=u[1],c=v[0],d=v[1];
                    Row diff{{a,1},{b,-1}},sum=diff;
                    add(diff,c,-1); add(diff,d,1);
                    add(sum,c,1); add(sum,d,-1);
                    if (affine.proves(diff) || affine.proves(sum)) continue;
                    for (int sx:{1,-1}) {
                        const auto& x=sx==1?diff:sum;
                        if (!coords[0].proves(x)) continue;
                        for (int sy:{1,-1}) {
                            const auto& y=sy==1?diff:sum;
                            if (!coords[1].proves(y)) continue;
                            Row reflection;
                            add(reflection,line(a,b),1);
                            add(reflection,line(c,d),1);
                            add(reflection,l,-2);
                            if (sx!=sy && root(line(a,b))==root(line(c,d)) &&
                                angles.proves(reflection)) continue;
                            int id=step("both projections of "+g.format("vector",u)+" and "+
                                g.format("vector",v)+" along "+variable(l,true),{
                                check(coords[0],x,sx==1?"equal x":"opposite x"),
                                check(coords[1],y,sy==1?"equal y":"opposite y")});
                            if (sx==sy) equation(affine,x,id);
                            else equation(angles,reflection,id);
                            fact("eq",{a,b,c,d},id);
                        }
                    }
                }
        // Look for reflected segments up to a common rational scale.
        // Normalize the two reduced components together, then search
        // for a partner with the same x form and negated y form.
        set<int> relevant;
        for (auto& basis:coords) for (auto& [_,row]:basis.rows)
            for (auto [i,c]:row.remainder) relevant.insert(i);
        map<pair<Row,Row>,pair<int,int>> forms;
        for (int a:relevant) for (int b:relevant) if (a<b) {
            Row delta{{a,1},{b,-1}};
            Row x=coords[0].reduce(delta).remainder;
            if (x.empty()) continue;
            Row y=coords[1].reduce(delta).remainder;
            if (y.empty()) continue;
            int scale=x.begin()->second,inv=inverse(scale);
            for (auto& [_,c]:x) c=field(1LL*c*inv);
            for (auto& [_,c]:y) c=field(-1LL*c*inv);
            auto found=forms.find({x,y});
            for (auto& [_,c]:y) c=-c;
            forms.try_emplace({x,y},line(a,b),scale);
            if (found==forms.end()) continue;
            auto [other,denom]=found->second;
            Row reflection;
            add(reflection,line(a,b),1); add(reflection,other,1); add(reflection,l,-2);
            if (angles.proves(reflection)) continue;
            int ratio=field(1LL*scale*inverse(denom));
            auto v=ends(other);
            Row dx=delta,dy=delta;
            add(dx,v[0],-ratio); add(dx,v[1],ratio);
            add(dy,v[0],ratio); add(dy,v[1],-ratio);
            int ix=check(coords[0],dx,"x components proportional");
            int iy=check(coords[1],dy,"y components oppositely proportional");
            if (ix && iy) equation(angles,reflection,step("reflection along "+variable(l,true)+
                " with scale "+to_string(ratio)+" modulo "+to_string(prime),{ix,iy}));
        }
    }
}
} // namespace geo
