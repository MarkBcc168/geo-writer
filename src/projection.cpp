#include "prover.hpp"
#include <unordered_set>

namespace geo {
void Prover::project() {
    // Group only directions proved parallel or perpendicular. An observed
    // numerical match must never serve as a projection premise.
    map<Row,Ids> buckets;
    for (auto& [pivot,row]:angles.rows) {
        Row key=angles.normalForm({{pivot,1}});
        key.erase(-1);
        buckets[key].push_back(pivot);
    }
    for (auto& p:projections) {
        auto key=angles.normalForm({{p.axis,1}});
        key.erase(-1);
        buckets[key].push_back(p.axis);
    }
    map<int,vector<const Projection*>> byAxis;
    for (const auto& p:projections) byAxis[p.axis].push_back(&p);
    vector<const Group*> lengths;
    for (const auto& group:groups) if (group.kind==Length) lengths.push_back(&group);
    for (auto& [key,axes]:buckets) {
        if (key.size()==1 && key.begin()->second==1) axes.push_back(key.begin()->first);
        ranges::sort(axes);
        axes.erase(unique(axes.begin(),axes.end()),axes.end());
        if (axes.size()<2) continue;
        int l=axes.front();
        // Affine rows, projection lists and incidence facts only grow.
        // Revisit a frame when any premise or certified orientation changes.
        Ids frame{int(affine.rows.size()),int(onReason.size())};
        vector<array<int,3>> directions;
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
            directions.push_back({j,parity,why});
            frame.push_back(j);
            frame.push_back(parity);
            frame.push_back(int(byAxis[j].size()));
            break;
        }
        if (!processedFrames.insert(move(frame)).second) continue;
        array<Basis,2> coords{affine,affine};
        for (auto [j,parity,why]:directions) {
            for (auto p:byAxis[j]) {
                int reason=g.opt.proof?step("change projection frame",{why,p->reason}):1;
                coords[parity].insert(p->row,reason);
            }
            if (j>=size) {
                auto ab=ends(j);
                int reason=g.opt.proof?step("equal projected coordinates of "+variable(j,true),{why}):1;
                coords[1-parity].insert({{ab[0],1},{ab[1],-1}},reason);
            } else anchors[parity].push_back(j);
        }
        // Evaluate each reduced point at a fixed field assignment. Unequal
        // evaluations rule out equality. Hits still require both exact checks.
        vector<array<int,2>> value(size);
        for (int k:{0,1}) {
            map<Row,Ids> classes;
            for (int i:pts) {
                auto form=coords[k].normalForm({{i,1}});
                for (auto [j,c]:form)
                    value[i][k]=field(value[i][k]+1LL*c*field(1LL*j*j+31*j+1));
                classes[move(form)].push_back(i);
            }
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
        for (auto group:lengths)
            for (auto& u:group->terms) if (included(u)) for (auto& v:group->terms)
                if (u<v && included(v)) {
                    int a=u[0],b=u[1],c=v[0],d=v[1];
                    auto component=[&](int i,int j,int k) {
                        return abs(field(value[i][k]-value[j][k]));
                    };
                    if (component(a,b,0)!=component(c,d,0) ||
                        component(a,b,1)!=component(c,d,1)) continue;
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
        scaledReflections(l,coords,value);
    }
}

void Prover::scaledReflections(int l,const array<Basis,2>& coords,
                               const vector<array<int,2>>& value) {
    // Look for reflected segments up to a common rational scale.
    // Normalize the two reduced components together, then search
    // for a partner with the same x form and negated y form.
    set<int> relevant;
    for (auto& basis:coords) for (auto& [_,row]:basis.rows)
        for (auto [i,c]:row.remainder) relevant.insert(i);
    // Under the same evaluation, reflected segments have opposite
    // slopes. Keep zero components unconditionally (a nonzero form
    // can evaluate to zero). Only exact rows below may certify a hit.
    // Batch inversion: one field inverse per frame instead of one per
    // segment. Store the product preceding x, then remove factors in
    // reverse order. Keep the original traversal order for exact checks.
    struct Segment { int a,b,slope; };
    vector<Segment> segments;
    int product=1;
    for (int a:relevant) for (int b:relevant) if (a<b) {
        int x=field(value[a][0]-value[b][0]);
        int y=field(value[a][1]-value[b][1]);
        segments.push_back({a,b,x && y?product:0});
        if (x && y) product=field(1LL*product*x);
    }
    unordered_set<int> slopes;
    int reciprocal=inverse(product);
    for (auto it=segments.rbegin();it!=segments.rend();++it) {
        auto& [a,b,slope]=*it;
        if (slope) {
            int x=field(value[a][0]-value[b][0]);
            int y=field(value[a][1]-value[b][1]);
            slope=field(1LL*y*field(1LL*reciprocal*slope));
            reciprocal=field(1LL*reciprocal*x);
        }
        slopes.insert(slope);
    }
    map<pair<Row,Row>,pair<int,int>> forms;
    for (auto [a,b,slope]:segments) {
        if (!slopes.contains(-slope)) continue;
        Row delta{{a,1},{b,-1}};
        Row x=coords[0].normalForm(delta);
        if (x.empty()) continue;
        Row y=coords[1].normalForm(delta);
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
} // namespace geo
