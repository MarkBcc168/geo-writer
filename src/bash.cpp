#include "bash.hpp"
#include <limits>

namespace geo {
BashIndex::BashIndex(const Scene& g) {
    for (int a=0;a<g.roots;a++) for (int b=a+1;b<g.roots;b++) {
        // For triangle_side the fourth point lies on the second-third side.
        if (g.start=="triangle_side" && b==3) continue;
        auto& frame=frames.emplace_back(g.obj.size());
        frame[a].onAxis=frame[b].onAxis=true;
        if (g.start=="triangle_side" && a==1 && b==2) frame[3].onAxis=true;
        for (int i=g.roots;i<int(g.obj.size());i++) {
            const auto& op=g.obj[i].op;
            const auto& args=g.obj[i].args;
            auto& e=frame[i];
            const auto& x=frame[args[0]];
            const auto& y=frame[args[1]];
            bool on=x.onAxis && y.onAxis;
            bool original=true,allOn=true;
            for (int j:args) {
                e.depth=max(e.depth,frame[j].depth);
                original &= j<g.roots;
                allOn &= frame[j].onAxis;
            }
            // For circles onAxis refers to the center, not the circumference.
            if (op=="circle") e.onAxis=x.onAxis;
            else if (op=="midpoint" || op=="reflect_point" || op=="antipode" ||
                     op=="diameter" || op=="parallelogram") e.onAxis=allOn;
            else if (op=="line" || op=="perpendicular_bisector") e.aligned=on;
            else if (op=="parallel_line" || op=="perpendicular_line") e.aligned=y.aligned;

            e.bisector=op=="incenter" || op=="excenter" || op=="incircle" ||
                       op=="angle_bisector" || op=="external_bisector" ||
                       op=="arc_midpoint" || op=="opposite_arc_midpoint";
            if (op=="circumcenter" || op=="orthocenter" || op=="circumcircle") {
                e.center=original;
                e.nonlinear=!original;
            } else if (op=="trapezoid" || op=="circle_circle") e.nonlinear=!on;
            else if (op=="foot" || op=="reflect_line") e.nonlinear=!y.aligned;
            else if (op=="line_circle") e.nonlinear=!x.aligned;
            else if (op=="intersect") e.nonlinear=true;
            e.depth+=e.nonlinear;
        }
    }
}

long long BashIndex::score(const Group& group,const Ids& dependencies) const {
    long long best=numeric_limits<long long>::max();
    for (const auto& frame:frames) {
        int depth=0, nonlinear=0, centers=0;
        bool bisector=false;
        for (int i:dependencies) {
            const auto& e=frame[i];
            depth=max(depth,e.depth);
            nonlinear+=e.nonlinear;
            centers+=e.center || e.bisector;
            bisector |= e.bisector;
        }
        // Dependencies count once, but every occurrence in the goal matters.
        long long goal=0;
        for (const auto& term:group.terms) for (int i:term) goal+=frame[i].depth;
        int verification=group.kind==Angle?2:group.kind==Length?1:0;
        best=min(best,2*goal+2*depth+nonlinear+centers+3*bisector+verification);
    }
    return best;
}
} // namespace geo
