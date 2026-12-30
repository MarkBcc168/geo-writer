#include "../src/rewrite.hpp"
#include <cassert>
using namespace geo;

static Scene sample(string input, set<string> allowed, int count=1) {
    Options opt;
    opt.points=count;
    for (auto& [name,_]:tools) if (!allowed.contains(name)) opt.disabled.insert(name);
    Scene scene(opt,1);
    istringstream source("triangle(A,B,C)\n"+input);
    scene.parse(source);
    scene.generate();
    return scene;
}
int main() {
    // Only an explicit public point may be sampled. The nested point
    // and the private circle remain usable in written constructions.
    auto a=sample("_k=circle(A,midpoint(B,C))\n_M=midpoint(A,B)\nX=orthocenter(A,B,C)",
                  {"reflect_point"},20);
    assert(a.ofType('P').size()==26);
    for (int i=a.initial;i<int(a.obj.size());i++)
        for (int j:a.obj[i].args) assert(j<3 || j>=a.initial || j==a.names.at("X"));

    string tangent="_k=tangent(A,circumcircle(A,B,C))";
    assert(sample(tangent,{"antipode","foot"}).ofType('P').size()==3);
    assert(sample(tangent+"\nX=intersect(_k,line(B,C))",{}).ofType('P').size()==4);
    // The random circumcircle is identical to the private helper.
    // Its rediscovery makes an antipode possible.
    assert(sample(tangent,{"circumcircle","antipode"}).ofType('P').size()==4);
    auto g=sample("l=parallel_line(B,perpendicular_bisector(A,C))\n"
                  "k=circle(A,B,C)\nM=midpoint(A,B)\nn=line(M,C)",{});
    g.simplify(readRewrites("simplifications"));
    const auto& line=g.obj[g.names.at("l")];
    assert(line.op=="perpendicular_line" && line.depth==0);
    assert(g.obj[line.args[1]].op=="line");
    assert(g.obj[g.names.at("k")].depth==0 && g.obj[g.names.at("n")].depth==1);
    auto h=sample("M=midpoint(A,B)\nl=line(M,A)\nD=trapezoid(A,B,C)\nk=circumcircle(D,B,C)",{});
    h.simplify(readRewrites("simplifications"));
    assert(operands("line",h.obj[h.names.at("l")].args)==Ids({0,1}));
    assert(operands("circumcircle",h.obj[h.names.at("k")].args)==Ids({0,1,2}));
}
