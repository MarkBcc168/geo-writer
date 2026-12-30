#include "../src/generalize.hpp"
#include <cassert>
using namespace geo;

int main() {
    // Treat the last line and its foot as generated helpers.
    for (bool bisector:{false,true}) {
        Scene g({},17);
        istringstream source("triangle(A,B,C)\nM=midpoint(A,B)");
        g.parse(source);
        int l=g.add(bisector?"perpendicular_bisector":"line",{0,1});
        int x=g.add("foot",{2,l});
        Generalizations search(g,{});
        auto suggestions=[&](Group h) {
            vector<Generalization> found;
            assert(search.keep(h,g.closure(h.points()),found));
            Ids ids(g.obj.size());
            iota(ids.begin(),ids.end(),0);
            set<string> lines;
            for (auto& c:found) if (c.target==l) lines.insert(c.describe(g,ids));
            return lines;
        };
        if (bisector) {
            assert(suggestions({Direction,{{3,x},{2,x}},1})==
                   set<string>{"_4 = line_through(midpoint(A, B))"});
            assert(suggestions({Direction,{{0,1},{2,x}},2})==
                   set<string>{"_4 = line_perpendicular(line(A, B))"});
            assert(suggestions({Length,{{0,x},{1,x}}}).empty());
        } else {
            Group h{Direction,{{0,x},{2,x}},1};
            assert(suggestions(h)==set<string>{"_4 = line_through(A)"});
            g.opt.filterGeneralizationsB=true;
            vector<Generalization> found;
            assert(!search.keep(h,g.closure(h.points()),found));
        }
    }
}
