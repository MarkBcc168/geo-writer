#include "rewrite.hpp"
#include <filesystem>
#include <fstream>
#include <cctype>
#include <tuple>

namespace geo {
// Normalize the interchangeable operands of each construction.
Ids operands(const string& op,Ids a) {
    if (op=="line" || op=="midpoint" || op=="perpendicular_bisector" || op=="diameter" ||
        op=="intersect" || op=="circumcenter" || op=="orthocenter" || op=="incenter" ||
        op=="circumcircle" || op=="incircle") ranges::sort(a);
    else if (op=="excenter" && a[1]>a[2]) swap(a[1],a[2]);
    else if (op=="circle_circle" && a[0]>a[1]) swap(a[0],a[1]);
    else if ((op=="angle_bisector" || op=="external_bisector" || op=="parallelogram" ||
              op=="arc_midpoint" || op=="opposite_arc_midpoint")
             && a[0]>a[2]) swap(a[0],a[2]);
    return a;
}

namespace {
struct Parser {
    string file;
    vector<pair<string,int>> words;
    size_t pos=0;
    map<string,char> variables;
    bool rhs=false;

    [[noreturn]] void error(const string& msg) const {
        int line=words[min(pos,words.size()-1)].second;
        throw runtime_error(file+":"+to_string(line)+": "+msg);
    }
    bool take(const string& word) {
        if (pos==words.size() || words[pos].first!=word) return false;
        pos++;
        return true;
    }
    Expression parse(char expected=0,int level=0) {
        if (level>64) error("pattern nested too deeply");
        if (pos==words.size() || !isalpha((unsigned char)words[pos].first[0]))
            error("expected construction or variable");
        Expression e{words[pos++].first,{}};
        if (!take("(")) {
            if (!expected) error("expected a construction on the left");
            if (rhs && !variables.contains(e.op)) error("unbound variable "+e.op);
            if (variables.emplace(e.op,expected).first->second!=expected)
                error("inconsistent type for "+e.op);
            return e;
        }
        if (!tools.contains(e.op)) error("unknown construction "+e.op);
        // Resolve overloaded spellings before checking argument types.
        bool reverse=false;
        if (e.op=="intersect" || e.op=="circle" || e.op=="antipode") {
            vector<size_t> offsets{pos};
            int depth=0;
            for (size_t i=pos;i<words.size();i++) {
                auto& w=words[i].first;
                if (w=="(") depth++;
                if (w==")" && --depth<0) break;
                if (!depth && w==",") offsets.push_back(i+1);
            }
            auto type=[&](size_t index)->char {
                auto i=offsets[index];
                if (i>=words.size()) return 0;
                auto& name=words[i].first;
                if (i+1<words.size() && words[i+1].first=="(" && tools.contains(name))
                    return tools.at(name)[0][0];
                return variables.contains(name)?variables.at(name):0;
            };
            if (offsets.size()==3 && e.op=="circle") e.op="circumcircle";
            if (offsets.size()==3 && e.op=="intersect") {
                reverse=type(1)=='L';
                e.op=type(0)=='C' && !reverse?"circle_circle":"line_circle";
            }
            if (offsets.size()==2 && e.op=="antipode")
                reverse=type(0)=='P' || type(1)=='C';
        }
        auto sig=tools.at(e.op)[0];
        if (reverse) swap(sig[1],sig[2]);
        if (expected && sig[0]!=expected) error("wrong result type for "+e.op);
        for (size_t i=1;i<sig.size();i++) {
            if (i>1 && !take(",")) error("expected comma in "+e.op);
            e.args.push_back(parse(sig[i],level+1));
        }
        if (!take(")")) error("expected ) after "+e.op);
        if (reverse) swap(e.args[0],e.args[1]);
        return e;
    }
    void load(Rewrites& rules) {
        ifstream in(file);
        if (!in) throw runtime_error("cannot read "+file);
        string line;
        for (int n=1;getline(in,line);n++) {
            auto comment=line.find('#');
            if (comment!=string::npos) line.resize(comment);
            for (size_t i=0;i<line.size();) {
                if (isspace((unsigned char)line[i])) { i++; continue; }
                size_t start=i++;
                if (line[start]=='-' && i<line.size() && line[i]=='>') i++;
                else if (isalpha((unsigned char)line[start]))
                    while (i<line.size() && (isalnum((unsigned char)line[i]) || line[i]=='_')) i++;
                words.emplace_back(line.substr(start,i-start),n);
            }
        }
        while (pos<words.size()) {
            variables.clear();
            rhs=false;
            auto from=parse();
            if (!take("->")) error("expected ->");
            rhs=true;
            auto to=parse(tools.at(from.op)[0][0]);
            rules.byOperation[from.op].push_back({move(from),move(to)});
        }
    }
};

using Bindings=map<string,int>;
vector<Bindings> match(const Scene& g,const Expression& e,int id,const Bindings& vars) {
    if (e.args.empty()) {
        auto next=vars;
        if (next.emplace(e.op,id).first->second!=id) return {};
        return {move(next)};
    }
    auto& obj=g.obj[id];
    if (obj.op!=e.op) return {};
    vector<Bindings> result;
    auto canonical=operands(obj.op,obj.args);
    auto order=obj.args;
    ranges::sort(order);
    do {
        if (operands(obj.op,order)!=canonical) continue;
        vector<Bindings> current{vars};
        for (size_t i=0;i<order.size() && !current.empty();i++) {
            vector<Bindings> next;
            for (auto& binding:current)
                for (auto& b:match(g,e.args[i],order[i],binding)) next.push_back(move(b));
            current=move(next);
        }
        for (auto& b:current) result.push_back(move(b));
    } while (next_permutation(order.begin(),order.end()));
    return result;
}

int cost(const string& op) {
    static const map<string,int> weights={
        {"midpoint",1},{"reflect_point",1},{"foot",2},{"antipode",2},{"parallelogram",2},
        {"reflect_line",3},{"intersect",3},{"trapezoid",4},{"line_circle",5},{"circle_circle",6}
    };
    return weights.contains(op)?weights.at(op):2;
}
} // namespace

Rewrites readRewrites(const string& folder) {
    set<filesystem::path> paths;
    for (auto& entry:filesystem::directory_iterator(folder))
        if (entry.path().extension()==".rules") paths.insert(entry.path());
    Rewrites rules;
    for (auto& path:paths) {
        Parser parser;
        parser.file=path.string();
        parser.load(rules);
    }
    return rules;
}

// Do not assume topological ID order while replacements are in progress.
bool improve(Scene& g,int target,const string& op,const Ids& args) {
    auto& obj=g.obj[target];
    int depth=depthOf(g.obj,obj.type,args);
    if (depth>obj.depth || (op==obj.op && args==obj.args)) return false;
    // Zero-depth helpers can share a depth with their children.
    // Check for cycles even when the new expression has fewer steps.
    auto complexity=[](const string& op) {
        if (op=="line" || op=="point") return 0;
        if (tools.at(op)[0][0]=='C') return 3;
        if (op=="circumcenter" || op=="orthocenter" || op=="incenter" || op=="excenter") return 2;
        return 1;
    };
    auto rank=[&](const string& name,Ids pending) {
        set<int> seen;
        int points=0,steps=0,weight=complexity(name);
        while (!pending.empty()) {
            int i=pending.back();
            pending.pop_back();
            if (!seen.insert(i).second) continue;
            const auto& o=g.obj[i];
            points+=o.type=='P';
            if (i>=g.roots) weight+=complexity(o.op);
            steps+=i>=g.roots;
            pending.insert(pending.end(),o.args.begin(),o.args.end());
        }
        return tuple{seen.contains(target),points,steps,cost(name),weight};
    };
    auto proposed=rank(op,args);
    if (get<0>(proposed) || (depth==obj.depth && proposed>=rank(obj.op,obj.args))) return false;
    obj.op=op;
    obj.args=args;
    obj.depth=depth;
    return true;
}

bool Rewrites::apply(Scene& g,int target,set<int>& helpers) const {
    auto it=byOperation.find(g.obj[target].op);
    if (it==byOperation.end()) return false;
    for (auto& rule:it->second) {
        for (auto& vars:match(g,rule.from,target,{})) {
            bool input=target<g.initial || helpers.contains(target);
            int start=g.obj.size();
            Ids rootArgs;
            auto build=[&](auto&& self,const Expression& e)->int {
                if (e.args.empty()) return vars.at(e.op);
                Ids args;
                for (auto& child:e.args) args.push_back(self(self,child));
                int before=g.obj.size();
                int id=g.add(e.op,args);
                if (&e==&rule.to) rootArgs=move(args);
                else {
                    if (id==before && g.obj[id].type=='P') throw Invalid{};
                    if (input && id>=g.initial && id<start && !helpers.contains(id))
                        throw Invalid{};
                }
                return id;
            };
            try {
                // add interns equal objects only after checking all samples.
                if (build(build,rule.to)==target && !rootArgs.empty() &&
                    improve(g,target,rule.to.op,rootArgs)) {
                    if (input)
                        for (int j=start;j<int(g.obj.size());j++) helpers.insert(j);
                    return true;
                }
            } catch (Invalid&) {}
            g.obj.resize(start);
        }
    }
    return false;
}
} // namespace geo
