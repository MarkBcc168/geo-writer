#include "../src/report.hpp"
#include <cassert>
using namespace geo;

static string output(const Report& report) {
    ostringstream out;
    auto original=cout.rdbuf(out.rdbuf());
    report.print();
    cout.rdbuf(original);
    return out.str();
}

int main() {
    Report report;
    auto rules=readRules("rules");
    Options options;
    options.easy=options.showEquivalents=true;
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
    // The three distinct pairs form one proved family at I. The
    // additional midpoint belongs to the sampled context, not a proof.
    auto text=output(report);
    assert(text.find("1 theorem group\n")!=string::npos);
    assert(text.find("equivalent: tangent_circle")!=string::npos);
    assert(text.find("known(I, T, _")!=string::npos);
    assert(text.find(") sampled(_")!=string::npos);

    // Leave the midpoint contact unsolved. The first three trials each
    // contain just one claim. Only the fourth trial connects the other
    // three directions, and its proved claims are hidden.
    erase_if(rules,[](auto& r){return r.name=="incenter.arc_foot";});
    options.disabledCoincidences.erase("tangent_line");
    options.easy=false;
    Report late;
    for (int i=0;i<4;i++) {
        Scene g(options,31+i);
        istringstream source(R"(triangle(A,B,C)
I=incenter(A,B,C)
X=arc_midpoint(B,A,C)
T=line_circle(line(I,X),circumcircle(A,B,C),X)
M=midpoint(I,B)
)");
        g.parse(source);
        int I=g.names.at("I");
        if (i!=3) g.add("circumcircle",{I,g.names.at("T"),g.names.at("M")});
        if (i==0 || i==3) g.add("circumcircle",{I,1,2});
        if (i==1 || i==3) g.add("diameter",{0,I});
        if (i==2 || i==3) g.add("perpendicular_line",{I,g.add("line",{0,I})});
        g.identifyTwins();
        late.collect(g,rules);
        if (i==2) assert(output(late).find("3 theorem groups")!=string::npos);
    }
    text=output(late);
    assert(text.find("1 theorem group\n")!=string::npos);
    assert(text.find("tangent_line(")!=string::npos);
    assert(text.find("[proved]")==string::npos);
    auto first=text.find("equivalent: tangent_");
    assert(first!=string::npos && text.find("equivalent: tangent_",first+1)!=string::npos);
}
