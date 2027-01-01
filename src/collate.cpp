#include "report.hpp"

namespace geo {
// A direction term is an implicit line. Tangencies use named objects.
// Index by the center's x-coordinate or unsigned distance to the origin,
// then check the full geometry on every reference drawing.
int Report::curveId(const Ids& key) {
    if (auto it=alias.find(key);it!=alias.end()) return it->second;
    Curve curve{key.size()==2?'L':catalog.obj[key.front()].type,{},{}};
    try {
        for (int j:key) if (invalid.contains(j)) throw Invalid{};
        for (int s=0;s<samples;s++) {
            auto value=[&](int k){return catalog.obj[key[k]].value[s];};
            curve.values[s]=key.size()==2?evaluate("line",value(0),value(1),{}):value(0);
        }
        auto& v=curve.values[0];
        double x=curve.type=='C'?v.p.real():abs(cross(v.p,v.d));
        for (auto it=byPosition.lower_bound(x-eps);it!=byPosition.end() && it->first<=x+eps;++it) {
            auto& prev=curves[it->second];
            if (prev.type!=curve.type) continue;
            int s=0;
            while (s<samples && same(curve.type,curve.values[s],prev.values[s])) ++s;
            if (s==samples) return alias[key]=it->second;
        }
        byPosition.emplace(x,curves.size());
    } catch (Invalid&) {
        // Still aggregate exact repetitions of this construction.
    }
    int id=curves.size();
    curves.push_back(move(curve));
    return alias[key]=id;
}

void Report::record(const Scene& g,const Group& group,const Ids& global,Prover& prover) {
    for (auto term:group.terms) {
        Ids key;
        for (int i:term) key.push_back(global[i]);
        auto& curve=curves.at(alias.at(key));
        auto& known=certified[key];
        auto add=[&](int i,bool proved) {
            int p=global[i];
            if (proved) known.insert(p);
            if (!curve.members.insert(p).second) return;
            Ids pending{p};
            while (!pending.empty()) {
                int j=pending.back();
                pending.pop_back();
                if (!used.insert(j).second) continue;
                auto& args=catalog.obj[j].args;
                pending.insert(pending.end(),args.begin(),args.end());
            }
        };
        if (term.size()==1) {
            int k=term.front();
            for (int p:prover.provedMembers(k)) add(p,true);
            for (int p:g.ofType('P')) if (g.on(p,k)) add(p,false);
        } else {
            int a=term[0],b=term[1];
            for (int p:g.ofType('P')) {
                if (p==a || p==b) { add(p,true); continue; }
                Goal col{"collinear",{a,b,p}};
                if (trueGoal(g,col)) add(p,prover.prove(col));
            }
        }
    }
}

void Report::writeEntries(ostream& out) const {
    for (auto& [_,bucket]:buckets) for (auto& entry:bucket) {
        out<<entry.text<<'\n';
        for (auto& key:entry.curves) {
            int id=alias.at(key);
            auto& curve=curves[id];
            auto& known=certified.at(key);
            if (key.size()==2 && curve.members.size()==2) continue;
            string name=key.size()==2?catalog.format("line",key):catalog.obj[key.front()].name;
            out<<"  curve: "<<(curve.type=='C'?"circle":"line")<<" #"<<id+1<<" "<<name;
            auto list=[&](bool proved) {
                bool first=true;
                for (int p:curve.members) if (known.contains(p)==proved) {
                    out<<(first?(proved?" known(":" sampled("):", ")<<catalog.obj[p].name;
                    first=false;
                }
                if (!first) out<<")";
            };
            list(true);
            list(false);
            out<<'\n';
        }
    }
}
} // namespace geo
