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
    // One chord preserves cyclicity, but the angle at C needs C as well.
    Scene g({},17);
    istringstream source("triangle(A,B,C)");
    g.parse(source);
    int k=g.add("circumcircle",{0,1,2});
    int l=g.add("perpendicular_line",{0,g.add("line",{1,2})});
    int x=g.add("line_circle",{l,k,0});
    Group h{Angle,{{0,x,1},{0,2,1}}};
    Generalization chord{k,"circle_through",{0,1}}, one{k,"circle_through",{0}};
    assert(!chord.holds(g,h,g.closure(h.points())));
    assert(!one.holds(g,h,g.closure(h.points())));
    int z=g.add("line_circle",{g.add("parallel_line",{1,l}),k,1});
    Group cyclic{Cyclic,{{0},{1},{x},{z}}};
    assert(chord.holds(g,cyclic,g.closure(cyclic.points())));
    assert(!one.holds(g,cyclic,g.closure(cyclic.points())));
    int w=g.add("circle",{2,0});
    int y=g.add("antipode",{w,0});
    Group equal{Length,{{2,0},{2,y}}};
    Generalization center{w,"circle_centered",{2}};
    assert(!center.holds(g,equal,g.closure(equal.points())));
}
