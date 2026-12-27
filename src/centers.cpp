#include "prover.hpp"

namespace geo {
// A sampled center is just a search hint. Prove that the candidate lies
// on two independent lines through the center, with no auxiliary points.
void Prover::identifyCenters() {
    for (auto [o,k]:centerCandidates) {
        if (known.contains({"center",{o,k}}) || !circles.contains(k)) continue;
        const auto& circle=circles.at(k);
        array<Point,samples> first{};
        int reason=0;
        auto constraint=[&](int a,int b,bool normal,int why) {
            if (!why) return false;
            for (int s=0;s<samples;s++) {
                Point d=g.p(b,s)-g.p(a,s);
                if (normal) d*=Point(0,1);
                d/=abs(d);
                if (!reason) first[s]=d;
                else if (close(cross(first[s],d))) return false;
            }
            if (!reason) { reason=why; return false; }
            fact("center",{o,k},step("unique intersection of center lines",{reason,why}));
            return true;
        };
        for (auto [l,a,id]:circle.tangents) if (a!=o) {
            int why=check(angles,{{line(a,o),1},{l,-1},{-1,-1}},"normal to tangent");
            if (why && constraint(a,o,false,step("radius along tangent normal",{id,why}))) break;
        }
        if (known.contains({"center",{o,k}})) continue;
        for (auto [a,b,id]:circle.diameters) if (a!=o && b!=o) {
            int why=check(angles,turn({a,o,b}),"point on diameter line");
            if (why && constraint(a,b,false,step("center on diameter",{id,why}))) break;
        }
        if (known.contains({"center",{o,k}})) continue;
        for (auto [a,ia]:circle.members) {
            if (a==o) continue;
            for (auto [b,ib]:circle.members) {
                if (b>=a) break;
                if (b==o) continue;
                int why=equal(line(o,a),line(o,b));
                if (why && constraint(a,b,true,step("perpendicular bisector of chord",{ia,ib,why}))) break;
            }
            if (known.contains({"center",{o,k}})) break;
        }
    }
}
} // namespace geo
