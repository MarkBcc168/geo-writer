#include "linear.hpp"
#include <limits>
#include <charconv>
#include <cstdint>
#include <utility>

namespace geo {
template<class T> static T number(const string& text,T min,T max) {
    T value{};
    auto end=text.data()+text.size();
    auto result=from_chars(text.data(),end,value);
    if (result.ec!=errc{} || result.ptr!=end || value<min || value>max)
        throw runtime_error("invalid number: "+text);
    return value;
}

static string trim(const string& s) {
    auto first=s.find_first_not_of(" \t\r");
    if (first==string::npos) return {};
    return s.substr(first,s.find_last_not_of(" \t\r")-first+1);
}

static void setting(Options& opt,set<string>& seen,string key,const string& value) {
    replace(key.begin(),key.end(),'-','_');
    if (value.empty()) throw runtime_error("missing value for "+key);
    bool first=seen.insert(key).second;
    if (!first && key!="only" && key!="disable" && key!="disable_coincidences")
        throw runtime_error("duplicate setting "+key);
    auto choice=[&](string a,string b) {
        if (value!=a && value!=b) throw runtime_error(key+" expects "+a+" or "+b);
        return value==b;
    };
    if (key=="mode") opt.proof=choice("generate","proof");
    else if (key=="mixed_circles") opt.mixedCircles=number(value,0,numeric_limits<int>::max());
    else if (key=="tangencies") {
        if (value!="explicit" && value!="mixed" && value!="deep")
            throw runtime_error("tangencies expects explicit, mixed or deep");
        opt.tangencies=value;
    }
    else if (key=="scope") opt.local=choice("all","used");
    else if (key=="seed") opt.seed=number<uint64_t>(value,0,UINT64_MAX);
    else if (key=="trials") opt.trials=number(value,1,numeric_limits<int>::max());
    else if (key=="points") opt.points=number(value,0,numeric_limits<int>::max());
    else if (key=="depth_penalty") {
        size_t end=0;
        double c=stod(value,&end);
        if (end!=value.size() || !isfinite(c) || c<=0)
            throw runtime_error("depth_penalty must be finite and positive");
        opt.depthPenalty=c;
    }
    else if (key=="bound") opt.bound=number(value,1,prime/2-1);
    else if (key=="rules") opt.rules=value;
    else if (key=="simplifications") opt.simplifications=value;
    else if (key=="symmetry") opt.swap=value;
    else if (key=="symmetric_only") opt.symmetric=choice("false","true");
    else if (key=="show_easy") opt.easy=choice("false","true");
    else if (key=="show_bash_score") opt.showBash=choice("false","true");
    else if (key=="sort_by_bash_score") opt.sortBash=choice("false","true");
    else if (key=="minimum_bash_score") opt.minimumBash=number(value,0,numeric_limits<int>::max());
    else if (key=="show_equivalents") opt.showEquivalents=choice("false","true");
    else if (key=="filter_generalizations_a") opt.filterGeneralizationsA=choice("false","true");
    else if (key=="filter_generalizations_b") opt.filterGeneralizationsB=choice("false","true");
    else if (key=="disable" || key=="only" || key=="disable_coincidences") {
        if (key=="only" && first)
            for (auto& [op,_]:tools) opt.disabled.insert(op);
        if (value.back()==',') throw runtime_error("missing entry after comma");
        istringstream list(value);
        string item;
        while (getline(list,item,',')) {
            string op=trim(item);
            if (key=="disable_coincidences") {
                static const set<string> types={"collinear","cyclic","equal","angle","parallel","perpendicular","tangent_line","tangent_circle"};
                if (!types.contains(op)) throw runtime_error("unknown coincidence: "+op);
                opt.disabledCoincidences.insert(op);
                continue;
            }
            if (!tools.contains(op)) throw runtime_error("unknown tool: "+op);
            if (key=="only") opt.disabled.erase(op);
            else opt.disabled.insert(op);
        }
    } else throw runtime_error("unknown setting "+key);
}

// Read settings once before choosing a seed or loading rules. Keep blank
// lines in the construction so diagnostics refer to the original file.
pair<Options,string> readInput(istream& input) {
    Options opt;
    set<string> seen;
    string source,line;
    int n=0;
    while (getline(input,line)) {
        n++;
        string text=trim(line.substr(0,line.find('#')));
        auto eq=text.find('=');
        if (!text.empty() && (eq==string::npos || trim(text.substr(eq+1)).starts_with("point(") || trim(text.substr(eq+1)).starts_with("point "))) {
            source+=line+"\n";
            while (getline(input,line)) source+=line+"\n";
            break;
        }
        if (!text.empty()) {
            try {
                setting(opt,seen,trim(text.substr(0,eq)),trim(text.substr(eq+1)));
            } catch (const runtime_error& e) {
                throw runtime_error("line "+to_string(n)+": "+e.what());
            }
        }
        source+='\n';
    }
    if (opt.symmetric && opt.swap.empty()) opt.swap="B,C";
    return {opt,source};
}
} // namespace geo
