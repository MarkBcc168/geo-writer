#include "../src/report.hpp"
#include "../src/rewrite.hpp"
#include <iomanip>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
EM_JS(void, progress, (int trial,int total), {
    // Avoid flooding the UI with messages during many very short trials.
    const now=performance.now();
    if (trial===1 || trial===total || now-self.lastProgress>=100) {
        self.lastProgress=now;
        self.postMessage({trial:trial,total:total});
    }
});
#else
static void progress(int,int) {}
#endif

namespace geo {
pair<Options,string> readInput(istream&);

// Keep canonical object IDs in the report. The CLI's unfolded definitions
// are presentation text and cannot reliably reconstruct the original graph.
void Report::writeGraph(ostream& out) const {
    out<<catalog.start<<'\n';
    // Optional metadata preserves geometric pairs after definition cleanup.
    for (int i=0;i<int(catalog.obj.size());i++) {
        int j=catalog.obj[i].twin;
        if (j>i && catalog.obj[j].twin==i && catalog.obj[i].type=='P')
            out<<"@pair "<<i<<' '<<j<<'\n';
    }
    for (auto& o:catalog.obj) {
        out<<o.name<<' '<<o.op<<' '<<o.type;
        for (int i:o.args) out<<' '<<i;
        out<<'\n';
    }
    out<<'\n';
    for (auto& [_,bucket]:buckets)
        for (auto& text:bucket) out<<text<<'\n';
}

static void generateReport(const string& input,ostream& out) {
    // The worker can prepend rule paths. Keep all generated settings outside
    // the editor's line count, including when the editor starts with blanks.
    auto boundary=input.find('\f');
    istringstream settings(input.substr(0,boundary));
    auto [opt,source]=readInput(settings);
    if (boundary!=string::npos) source=input.substr(boundary+1);
    if (opt.proof) throw runtime_error("Use generation mode in the browser");
    opt.showEquivalents=opt.showBash=true;
    auto rules=readRules(opt.rules);
    auto rewrites=readRewrites(opt.simplifications);
    Report report;
    for (int i=0;i<opt.trials;i++) {
        progress(i+1,opt.trials);
        Scene scene(opt,opt.seed+i);
        istringstream in(source);
        scene.parse(in);
        scene.generate();
        scene.identifyTwins();
        scene.simplify(rewrites);
        report.collect(scene,rules);
    }
    report.writeGraph(out);
}

// Evaluate just the selected subgraph. Imported reports are untrusted.
static void diagram(istream& in,ostream& out) {
    map<int,pair<char,Shape>> values;
    int id;
    string op;
    out<<setprecision(16);
    while (in>>id) {
        if (!(in>>op) || values.contains(id)) throw Invalid{};
        Shape value{};
        char type='P';
        if (op=="given") {
            double x,y;
            if (!(in>>x>>y)) throw Invalid{};
            value.p={x,y};
        } else if (op=="point") {
            int k;
            double t;
            if (!(in>>k>>t)) throw Invalid{};
            auto [kind,curve]=values.at(k);
            if (kind=='P') throw Invalid{};
            value.p=curve.p+(kind=='L'?curve.d*t:polar(curve.r,t));
        } else {
            auto sig=tools.at(op)[0];
            type=sig[0];
            Shape a[3]{};
            for (size_t k=1;k<sig.size();k++) {
                int j;
                if (!(in>>j) || values.at(j).first!=sig[k]) throw Invalid{};
                a[k-1]=values.at(j).second;
            }
            value=evaluate(op,a[0],a[1],a[2]);
        }
        if (!isfinite(abs(value.p)+abs(value.d)+value.r)) throw Invalid{};
        values.emplace(id,pair{type,value});
        out<<id<<' '<<value.p.real()<<' '<<value.p.imag()<<' '
           <<value.d.real()<<' '<<value.d.imag()<<' '<<value.r<<'\n';
    }
}
} // namespace geo

extern "C" const char* geometry(int action,const char* input) {
    static std::string result;
    try {
        std::istringstream in(input);
        std::ostringstream out;
        if (action==0) geo::generateReport(input,out);
        else if (action==1) geo::diagram(in,out);
        else if (action==3) {
            geo::Scene scene({},1);
            scene.parse(in);
            out<<scene.symmetries();
        }
        else for (auto& [name,sig]:geo::tools) out<<name<<'\n'<<sig[1]<<'\n'<<sig[2]<<'\n';
        result=out.str();
    } catch (const geo::Invalid&) {
        result="!Degenerate construction. Move a vertex or reset the diagram.";
    } catch (const std::exception& e) { result=std::string("!")+e.what(); }
    return result.c_str();
}
