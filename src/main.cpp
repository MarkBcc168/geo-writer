#include "prover.hpp"
#include <fstream>
#include <charconv>

namespace geo {
void report(const Scene&,const Rules&);

static void usage() {
    cout<<R"(geo-writer [options] [input file, default stdin]
  --mode generate|proof       Generate problems or check prove statements
  --seed N --trials N         Defaults 1 and 1
  --points N                  Additional points per trial (default 50)
  --disable name,...          Exclude random tools (repeatable)
  --only name,...             Select random tools (repeatable)
  --symmetry B,C              Mirror constructions under a base-point swap
  --symmetric-only            Require symmetry (defaults to B,C)
  --show-easy                 Include completely proved groups
  --scope all|used            Proof scope (default all)
  --bound N                   Angle coefficient bound (default 10000)
  --rules path                Directory of .rules files (default rules)
  --tools                     List construction signatures
)";
}
template<class T> static T number(const string& text,T min,T max) {
    T value{};
    auto end=text.data()+text.size();
    auto result=from_chars(text.data(),end,value);
    if (result.ec!=errc{} || result.ptr!=end || value<min || value>max)
        throw runtime_error("invalid number: "+text);
    return value;
}
static int run(int argc,char** argv) {
    Options opt;
    string path;
    bool only=false;
    for (int i=1;i<argc;i++) {
        string key=argv[i];
        auto value=[&]() -> string {
            if (++i>=argc) throw runtime_error("missing value for "+key);
            return argv[i];
        };
        auto choice=[&](string a,string b) {
            string s=value();
            if (s!=a && s!=b) throw runtime_error("expected "+a+" or "+b);
            return s==b;
        };
        if (key=="--help" || key=="-h") { usage(); return 0; }
        else if (key=="--tools") {
            for (auto& [name,sig]:tools) cout<<name<<" "<<sig.substr(1)<<" -> "<<sig[0]<<'\n';
            return 0;
        } else if (key=="--mode") opt.proof=choice("generate","proof");
        else if (key=="--scope") opt.local=choice("all","used");
        else if (key=="--seed") opt.seed=number<uint64_t>(value(),0,UINT64_MAX);
        else if (key=="--trials") opt.trials=number(value(),1,1000000);
        else if (key=="--points") opt.points=number(value(),0,10000);
        else if (key=="--bound") opt.bound=number(value(),1,prime/2-1);
        else if (key=="--rules") opt.rules=value();
        else if (key=="--symmetry") opt.swap=value();
        else if (key=="--symmetric-only") opt.symmetric=true;
        else if (key=="--show-easy") opt.easy=true;
        else if (key=="--disable" || key=="--only") {
            if (key=="--only" && !only) {
                for (auto& [op,_]:tools) opt.disabled.insert(op);
                only=true;
            }
            istringstream list(value());
            string op;
            while (getline(list,op,',')) {
                if (!tools.contains(op)) throw runtime_error("unknown tool: "+op);
                if (key=="--only") opt.disabled.erase(op);
                else opt.disabled.insert(op);
            }
        } else if (key.starts_with("-") || !path.empty()) throw runtime_error("unknown option "+key);
        else path=key;
    }
    if (opt.symmetric && opt.swap.empty()) opt.swap="B,C";
    ifstream file;
    if (!path.empty()) {
        file.open(path);
        if (!file) throw runtime_error("cannot read "+path);
    }
    ostringstream source;
    source<<(path.empty()?cin.rdbuf():file.rdbuf());
    auto rules=readRules(opt.rules);
    for (int i=0;i<(opt.proof?1:opt.trials);i++) {
        Scene scene(opt,opt.seed+i);
        istringstream input(source.str());
        scene.parse(input);
        if (opt.proof && scene.goals.empty()) throw runtime_error("no prove statements");
        if (!opt.proof) {
            scene.generate();
            scene.identifyTwins();
            cout<<"Trial "<<i+1<<" seed "<<opt.seed+i<<" points "<<scene.ofType('P').size()<<'\n';
        }
        report(scene,rules);
    }
    return 0;
}
} // namespace geo

int main(int argc,char** argv) {
    try { return geo::run(argc,argv); }
    catch (const std::exception& e) { std::cerr<<"error: "<<e.what()<<'\n'; return 2; }
}
