#include "../src/report.hpp"
#include <cassert>
using namespace geo;

int main() {
    Report report;
    auto rules=readRules("rules");
    Options options;
    options.easy=true;
    options.tangencies="explicit";
    options.disabledCoincidences={"collinear","cyclic","parallel","perpendicular","angle","equal","tangent_line"};
    for (int i=0;i<2;i++) {
        Scene g(options,17+i);
        istringstream source(R"(triangle(A,B,C)
I=incenter(A,B,C)
X=arc_midpoint(B,A,C)
T=line_circle(line(I,X),circumcircle(A,B,C),X)
k=circumcircle(I,B,C)
d=diameter(A,I)
)");
        g.parse(source);
        // No trial has both midpoints or both circle definitions.
        int m=g.add("midpoint",{g.names.at("I"),i+1});
        g.add("circumcircle",{g.names.at("I"),g.names.at("T"),m});
        g.identifyTwins();
        report.collect(g,rules);
    }
    ostringstream out;
    auto original=cout.rdbuf(out.rdbuf());
    report.print();
    cout.rdbuf(original);
    // The shared tangent at I does not identify k with d. Each of the
    // three distinct pairs occurs once. The extra midpoint is contextual.
    string text=out.str();
    assert(text.find("3 theorem groups")!=string::npos);
    assert(text.find("known(I, T, _")!=string::npos);
    assert(text.find(") sampled(_")!=string::npos);
}
