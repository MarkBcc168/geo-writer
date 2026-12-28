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
    // For a chord AB and a vertex X, AB = 2R sin(AXB) in
    // absolute value. Reversing a directed angle preserves the absolute sine.
    auto sameSine=[&](Ids u,Ids v) {
        for (int sign:{1,-1}) {
            auto row=turn(u);
            accumulate(row,turn(v),sign);
            if (int id=check(angles,row,"equal absolute sines of "+g.format("angle",u)+
                             " and "+g.format("angle",v))) return id;
        }
        return 0;
    };
    auto chords=[&](int a,int b,int c,int d) {
        // Use AX as a shared chord of ABX and the circle through CDX.
        // Neither circumcenter needs to be present in the diagram.
        for (int x:pts) if (x!=a && x!=b && x!=c && x!=d) {
            auto sine=[&](int i,int j,int s) {
                auto u=g.p(i,s)-g.p(x,s),v=g.p(j,s)-g.p(x,s);
                return abs(cross(u,v))/(abs(u)*abs(v));
            };
            bool ok=true;
            for (int s=0;s<samples;s++) {
                double u=sine(a,b,s),v=sine(c,d,s);
                if (min(u,v)<eps || !close(u,v)) { ok=false; break; }
            }
            if (!ok) continue;
            int y=c==a?d:c;
            Ids circle{a,x,c,d};
            bool shared=a==c || a==d;
            if (!shared && !trueGoal(g,{"cyclic",circle})) continue;
            int first=sameSine({a,x,b},{c,x,d});
            if (!first) continue;
            int second=sameSine({a,b,x},{a,y,x});
            if (!second) continue;
            Ids reasons{first,second};
            if (!shared) {
                int id=cyclic(circle);
                if (!id) continue;
                reasons.push_back(id);
            }
            return step("sine rule with shared chord "+g.format("segment",{a,x}),reasons);
        }
        return 0;
    };
    for (auto& group:groups) if (group.kind==Length)
        for (auto& u:group.terms) if (included(u)) for (auto& v:group.terms)
            if (u<v && included(v) && root(line(u[0],u[1]))!=root(line(v[0],v[1]))) {
                for (int order=0;order<4;order++) {
                    int i=order/2,j=order%2;
                    int reason=witness(u[i],u[1-i],v[j],v[1-j]);
                    if (reason) { fact("eq",{u[0],u[1],v[0],v[1]},reason); break; }
                }
                if (root(line(u[0],u[1]))==root(line(v[0],v[1]))) continue;
                for (int i:{0,1}) {
                    int id=chords(u[i],u[1-i],v[0],v[1]);
                    if (!id) id=chords(v[i],v[1-i],u[0],u[1]);
                    if (id) { fact("eq",{u[0],u[1],v[0],v[1]},id); break; }
                }
            }
}
} // namespace geo
