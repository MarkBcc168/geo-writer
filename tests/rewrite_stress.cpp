#include "../src/rewrite.hpp"
#include <chrono>
#include <stdexcept>

using namespace geo;

// Independently evaluate the new graph: stored samples alone cannot
// detect stale parent IDs, invalid substitutions or numerical drift.
int main() {
    auto rules=readRewrites("simplifications");
    int trials=0,total=0,shorter=0,equalDepth=0,different=0;
    double seconds=0;
    for (string base:{"triangle(A,B,C)","triangle_side(A,B,C,D)",
                     "quadrilateral(A,B,C,D)","cyclic_quadrilateral(A,B,C,D)"}) {
        for (int seed=1;seed<=30;seed++) {
            Options opt;
            opt.points=seed%3==0?200:100;
            if (seed%2==0) opt.swap="B,C";
            Scene scene(opt,seed);
            istringstream input(base);
            scene.parse(input);
            scene.generate();
            scene.identifyTwins();
            Scene original=scene;
            auto start=chrono::steady_clock::now();
            scene.simplify(rules);
            seconds+=chrono::duration<double>(chrono::steady_clock::now()-start).count();

            Scene baseline=original;
            baseline.simplify(Rewrites{});
            map<string,string> definitions;
            for (int i=baseline.roots;i<int(baseline.obj.size());i++)
                if (baseline.obj[i].type=='P')
                    definitions.emplace(baseline.obj[i].name,baseline.definition(i));

            auto check=[&](bool ok,string what) {
                if (!ok) throw runtime_error(base+" seed "+to_string(seed)+" "+what);
            };
            Scene replay(opt,seed);
            istringstream again(base);
            replay.parse(again);
            map<string,int> ids;
            for (int i=scene.roots;i<int(scene.obj.size());i++) {
                auto& o=scene.obj[i];
                for (int j:o.args) check(j>=0 && j<i,"parent of "+o.name);
                int id=replay.add(o.op,o.args,o.name);
                check(id==i && replay.obj[i].depth==o.depth,"replay "+o.name);
                ids.emplace(o.name,i);
            }
            for (int i=original.roots;i<int(original.obj.size());i++) {
                auto& before=original.obj[i];
                if (before.type!='P') continue;
                int j=ids.at(before.name);
                auto& after=scene.obj[j];
                check(after.depth<=before.depth,"depth "+before.name);
                for (int s=0;s<samples;s++)
                    check(close(abs(original.p(i,s)-replay.p(j,s))),"point "+before.name);
                total++;
                different+=definitions.at(before.name)!=scene.definition(j);
                if (after.depth<before.depth) shorter++;
                else if (original.definition(i)!=scene.definition(j)) equalDepth++;
            }
            trials++;
        }
    }
    cout<<trials<<" trials, "<<total<<" generated points, "<<shorter
        <<" shallower, "<<equalDepth<<" changed at equal depth, "
        <<different<<" differing from numerical cleanup alone, "
        <<seconds<<" seconds in cleanup\n";
}
