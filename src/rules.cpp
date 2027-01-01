#include "rules.hpp"
#include <fstream>
#include <filesystem>

namespace geo {
static const map<string,int> predicates={
    {"iso",3},{"mid",3},{"col",3},{"right",3},{"perp",4},{"parallel",4},
    {"eq",4},{"cyclic",4},{"on",2},{"member",2},{"center",2},{"mirror",3},
    {"tangent",3},{"touching",3},{"bisect",4},{"bisector",4},{"foot",3},{"incenter",4},{"orth",4},{"turn",5},{"indirect",5},
    {"crossing",5},{"pedal",4},{"circum",4},
    {"diameter",3},{"contact",2},{"incircle",4},{"nine",2},{"feuerbach",2},{"arcfoot",4},{"arcaxis",5}
};
Rules readRules(const string& folder) {
    Rules result;
    set<filesystem::path> files;
    for (auto& entry:filesystem::directory_iterator(folder))
        if (entry.path().extension()==".rules") files.insert(entry.path());
    for (auto& path:files) {
        ifstream in(path);
        string line;
        int n=0;
        while (getline(in,line)) {
            n++;
            if (auto i=line.find('#');i!=string::npos) line.resize(i);
            istringstream stream(line);
            Rule r;
            if (!(stream>>r.name)) continue;
            auto error=[&]{throw runtime_error(path.string()+":"+to_string(n)+": malformed rule");};
            string op,vars;
            set<char> bound;
            while (stream>>op && op!="->") {
                if (op=="unequal") {
                    if (!(stream>>r.unequal) || r.unequal.size()!=4) error();
                    for (char v:r.unequal) if (!bound.contains(v)) error();
                    if (!(stream>>op) || op!="->") error();
                    break;
                }
                if (!(stream>>vars) || !predicates.contains(op) ||
                    int(vars.size())!=predicates.at(op)) error();
                for (char v:vars) {
                    if (v<'A' || v>'Z') error();
                    bound.insert(v);
                }
                r.when.push_back({op,vars});
            }
            if (op!="->" || r.when.empty()) error();
            if (!(stream>>op)) error();
            if (op.starts_with('?')) {
                r.sampled=true;
                op.erase(0,1);
                if (op!="col" && op!="cyclic" && op!="eq" && op!="parallel" && op!="perp") error();
            }
            r.op=op;
            bool linear=op=="ang" || op=="vec" || op=="proj";
            if (!linear && !predicates.contains(op)) error();
            int count=0;
            while (stream>>vars) {
                r.terms.push_back(vars);
                if (linear && vars.starts_with('-')) vars.erase(0,1);
                if (linear && vars=="90" && op=="ang") { count++; continue; }
                if (vars.empty() || (linear ? vars.size()>2 : int(vars.size())!=predicates.at(op))) error();
                for (char v:vars) if (!bound.contains(v)) error();
                count++;
            }
            if (!count || (!linear && count!=1) || (op=="proj" && count<2)) error();
            result.push_back(move(r));
        }
    }
    if (result.empty()) throw runtime_error("no rules found in "+folder);
    return result;
}

Matcher::Matcher(const Rules& r):rules(r) {
    for (auto& rule:r) for (auto& atom:rule.when)
        index[atom.name].byArgument.resize(atom.vars.size());
    // For each possible incoming premise, prefer exact lookups and
    // joins with more shared arguments. Never change rule priority.
    for (int i=0;i<int(r.size());i++) {
        auto& atoms=r[i].when;
        for (int start=0;start<int(atoms.size());start++) {
            Ids order{start};
            array<bool,26> bound{};
            while (order.size()<atoms.size()) {
                for (char x:atoms[order.back()].vars) bound[x-'A']=true;
                int best=-1;
                pair<bool,int> score{false,-1};
                for (int k=0;k<int(atoms.size());k++) {
                    if (ranges::find(order,k)!=order.end()) continue;
                    const auto& vars=atoms[k].vars;
                    int shared=ranges::count_if(vars,[&](char x){return bound[x-'A'];});
                    pair rank{shared==int(vars.size()),shared};
                    if (rank>score) { best=k; score=rank; }
                }
                order.push_back(best);
            }
            triggers[atoms[start].name].push_back({i,move(order)});
        }
    }
}
void Matcher::put(string name,Ids args,int reason) {
    auto it=index.find(name);
    if (it==index.end() || !it->second.seen.try_emplace(args,facts.size()).second) return;
    facts.push_back({move(name),move(args),reason});
}

// Different letters must denote different objects.
static bool bindArgs(Binding& b,const string& vars,const Ids& args) {
    for (int i=0;i<int(args.size());i++) {
        int& slot=b[vars[i]-'A'];
        if (slot<0) {
            if (ranges::find(b,args[i])!=b.end()) return false;
            slot=args[i];
        } else if (slot!=args[i]) return false;
    }
    return true;
}
void Matcher::join(const Rule& rule,const Ids& order,int pos,const Binding& b,Ids& proof,const Callback& emit) const {
    if (pos==int(rule.when.size())) { emit(rule,b,proof); return; }
    auto& [name,vars]=rule.when[order[pos]];
    const auto& table=index.at(name);
    // Orthocenter and parallelogram joins reuse all four labels. Look up
    // the exact permutation without walking a crowded endpoint index.
    if (ranges::all_of(vars,[&](char x){return b[x-'A']>=0;})) {
        Ids args;
        for (char x:vars) args.push_back(b[x-'A']);
        auto it=table.seen.find(args);
        if (it==table.seen.end() || it->second>=cursor) return;
        proof.push_back(facts[it->second].reason);
        join(rule,order,pos+1,b,proof,emit);
        proof.pop_back();
        return;
    }
    const Ids* best=&table.all;
    for (int i=0;i<int(vars.size());i++) {
        int id=b[vars[i]-'A'];
        if (id<0) continue;
        const auto& slots=table.byArgument[i];
        if (id>=int(slots.size()) || slots[id].empty()) return;
        if (best->size()>slots[id].size()) best=&slots[id];
    }
    for (int id:*best) {
        const auto& args=facts[id].args;
        bool compatible=true;
        for (size_t j=0;j<vars.size();j++) {
            int x=b[vars[j]-'A'];
            if (x>=0 && x!=args[j]) { compatible=false; break; }
        }
        if (!compatible) continue;
        auto next=b;
        if (!bindArgs(next,vars,facts[id].args)) continue;
        proof.push_back(facts[id].reason);
        join(rule,order,pos+1,next,proof,emit);
        proof.pop_back();
    }
}
void Matcher::run(const Callback& emit) {
    while (cursor<facts.size()) {
        const auto& f=facts[cursor];
        for (auto& [i,order]:triggers.at(f.name)) {
            Binding b;
            b.fill(-1);
            if (!bindArgs(b,rules[i].when[order.front()].vars,f.args)) continue;
            Ids proof{f.reason};
            join(rules[i],order,1,b,proof,emit);
        }
        auto& table=index.at(f.name);
        table.all.push_back(cursor);
        for (int i=0;i<int(f.args.size());i++) {
            auto& slots=table.byArgument[i];
            if (int(slots.size())<=f.args[i]) slots.resize(f.args[i]+1);
            slots[f.args[i]].push_back(cursor);
        }
        cursor++;
    }
}
} // namespace geo
