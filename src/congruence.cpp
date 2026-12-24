#include "prover.hpp"

namespace geo {
// Seek triangles AXB and CYD witnessing AB=CD. Index the first pair
// of equal sides so unrelated choices of X and Y are never enumerated.
void Prover::congruence() {
    map<pair<int,int>,Ids> bySide;
    for (auto& group:groups) if (group.kind==Length)
        for (auto& t:group.terms) if (included(t)) {
            int a=t[0],b=t[1],r=root(line(a,b));
            bySide[{a,r}].push_back(b);
            bySide[{b,r}].push_back(a);
        }
    auto witness=[&](int a,int b,int c,int d) {
        for (int x:pts) if (x!=a && x!=b) {
            int ax=line(a,x);
            auto it=bySide.find({c,root(ax)});
            if (it==bySide.end() || trueGoal(g,{"collinear",{a,x,b}})) continue;
            for (int y:it->second) {
                if (y==d || trueGoal(g,{"collinear",{c,y,d}})) continue;
                for (int sign:{1,-1}) {
                    Row atX=turn({a,x,b});
                    accumulate(atX,turn({c,y,d}),sign);
                    int angle=check(angles,atX,"corresponding vertex angles");
                    if (!angle) continue;
                    int side=equal(ax,line(c,y));
                    Row atA=turn({x,a,b});
                    accumulate(atA,turn({y,c,d}),sign);
                    string triangles=g.format("triangle",{a,x,b})+" and "+g.format("triangle",{c,y,d});
                    if (int other=check(angles,atA,"corresponding base angles"))
                        return step("ASA "+triangles,{side,angle,other});
                    // Line angles admit supplementary included angles.
                    // Resolve that ambiguity from the two included angles.
                    if (int other=equal(line(b,x),line(d,y))) {
                        bool same=true;
                        for (int s=0;s<samples;s++) {
                            auto cosine=[&](int i,int j,int k) {
                                Point u=g.p(i,s)-g.p(j,s),v=g.p(k,s)-g.p(j,s);
                                return dot(u,v)/(abs(u)*abs(v));
                            };
                            if (!close(cosine(a,x,b),cosine(c,y,d))) same=false;
                        }
                        if (same) return step("SAS (sampled branch) "+triangles,{side,angle,other});
                    }
                }
            }
        }
        return 0;
    };
    for (auto& group:groups) if (group.kind==Length)
        for (auto& u:group.terms) if (included(u)) for (auto& v:group.terms)
            if (u<v && included(v) && root(line(u[0],u[1]))!=root(line(v[0],v[1]))) {
                for (int i:{0,1}) for (int j:{0,1}) {
                    int reason=witness(u[i],u[1-i],v[j],v[1-j]);
                    if (reason) fact("eq",{u[0],u[1],v[0],v[1]},reason);
                }
            }
}
} // namespace geo
