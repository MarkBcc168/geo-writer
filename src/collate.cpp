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
            curve.members.insert(p);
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

int Report::Directions::root(int x) const {
    auto it=parent.find(x);
    while (it!=parent.end() && it->second>=0) {
        x=it->second;
        it=parent.find(x);
    }
    return x;
}

void Report::Directions::join(int a,int b) {
    a=root(a);
    b=root(b);
    if (a==b) return;
    parent.try_emplace(a,-1);
    parent.try_emplace(b,-1);
    // Negative sizes at roots keep lookup logarithmic without mutation.
    if (parent[a]>parent[b]) swap(a,b);
    parent[a]+=parent[b];
    parent[b]=a;
}

// A marked tangency asks whether two directions at P agree. Substitute
// proved equals on either side, including a line in place of a circle.
// Freeze the forests only after the last trial so late proofs count.
Report::Families Report::groupedEntries() const {
    Families result;
    map<tuple<int,int,int,bool>,size_t> families;
    for (auto& [_,bucket]:buckets) for (auto& entry:bucket) {
        size_t index=result.size();
        auto& terms=entry.curves;
        if (terms.size()==2 && terms.front().size()==1) {
            auto& left=certified.at(terms[0]);
            auto& right=certified.at(terms[1]);
            for (int p:left) {
                if (!right.contains(p)) continue;
                auto it=directions.find(p);
                if (it==directions.end()) continue;
                int a=it->second.root(terms[0][0]),b=it->second.root(terms[1][0]);
                auto key=tuple{p,min(a,b),max(a,b),entry.proved};
                index=families.try_emplace(key,index).first->second;
                break;
            }
        }
        if (index==result.size()) result.push_back({&entry});
        else if (showEquivalents) result[index].push_back(&entry);
    }
    return result;
}

void Report::writeEntries(ostream& out,const Families& families,bool includeDefiningCurves) const {
    for (auto& family:families) for (auto item:family) {
        auto& entry=*item;
        if (item!=family.front()) out<<"  equivalent: ";
        out<<entry.text<<'\n';
        for (auto& key:entry.curves) {
            int id=alias.at(key);
            auto& curve=curves[id];
            auto& known=certified.at(key);
            // A point already named in the construction adds no incidence
            // information. The browser still needs IDs for navigation.
            const auto& anchors=key.size()==2?key:catalog.obj[key.front()].args;
            if (ranges::all_of(curve.members,[&](int p){
                return ranges::find(anchors,p)!=anchors.end();
            }) && (!includeDefiningCurves || key.size()==2)) continue;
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
