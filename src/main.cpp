#include "rewrite.hpp"
#include "report.hpp"
#include <fstream>
#include <utility>

namespace geo {


pair<Options,string> readInput(istream&);

static int run(int argc,char** argv) {
    string path=argc>1?argv[1]:"";
    if (argc>2) throw runtime_error("expected one input file, with settings at the top");
    if (path=="--help" || path=="-h") {
        cout<<"geo-writer [input.geo] (default stdin)\n"
              "Put settings before the construction, one per line. Example\n\n"
              "points = 20\nseed = 42\ntriangle(A,B,C)\n\n"
              "Use --symmetries < input.geo to list swaps, or --tools for constructions.\n";
        return 0;
    }
    if (path=="--tools") {
        for (auto& [name,sig]:tools) cout<<name<<" "<<sig[0].substr(1)<<" -> "<<sig[0][0]<<'\n';
        return 0;
    }
    if (path=="--symmetries") {
        auto [opt,source]=readInput(cin);
        opt.swap.clear();
        Scene scene(opt,1);
        istringstream in(source);
        scene.parse(in);
        cout<<scene.symmetries();
        return 0;
    }
    if (path.starts_with("-")) throw runtime_error("put run settings in the input file");
    ifstream file;
    if (!path.empty()) {
        file.open(path);
        if (!file) throw runtime_error("cannot read "+path);
    }
    auto [opt,source]=readInput(path.empty()?cin:file);
    auto rules=readRules(opt.rules);
    auto rewrites=opt.proof?Rewrites{}:readRewrites(opt.simplifications);
    Report report;
    for (int i=0;i<(opt.proof?1:opt.trials);i++) {
        if (!opt.proof) cerr<<"Trial "<<i+1<<"/"<<opt.trials<<" (seed "<<opt.seed+i<<")\n";
        Scene scene(opt,opt.seed+i);
        istringstream input(source);
        scene.parse(input);
        if (opt.proof && scene.goals.empty()) throw runtime_error("no prove statements");
        if (!opt.proof) {
            scene.generate();
            scene.identifyTwins();
            scene.simplify(rewrites);
            cerr<<"  Checking "<<scene.ofType('P').size()<<" points\n";
        }
        report.collect(scene,rules);
    }
    if (!opt.proof) report.print();
    return 0;
}
} // namespace geo

int main(int argc,char** argv) {
    try { return geo::run(argc,argv); }
    catch (const std::exception& e) { std::cerr<<"error: "<<e.what()<<'\n'; return 2; }
}
