#include "equivalence.hpp"

namespace geo {
namespace {
Row scaled(const Row& r,int factor) {
    Row result;
    accumulate(result,r,factor);
    return result;
}
}

// Length equality is unchanged by reversing individual segments and
// scaling all vectors by the same nonzero factor. Do not compare squared
// lengths or add metric equations to the prover.
vector<Row> EquivalenceIndex::affineKey(const Group& group) const {
    System vectors,best;
    set<int> factors;
    for (auto& t:group.terms) {
        auto v=p.affine.normalForm({{t[0],1},{t[1],-1}});
        if (v.empty()) return {};
        factors.insert(abs(v.begin()->second));
        vectors.push_back(move(v));
    }
    for (int f:factors) {
        System key;
        int scale=inverse(f);
        for (auto& v:vectors) {
            Row normalized=scaled(v,scale);
            if (normalized.begin()->second<0) normalized=scaled(normalized,-1);
            key.push_back(move(normalized));
        }
        ranges::sort(key);
        if (best.empty() || key<best) best=move(key);
    }
    return best;
}

vector<vector<Row>> EquivalenceIndex::equations(const Group& g) const {
    vector<System> systems;
    if (g.kind==Collinear || g.kind==Cyclic) {
        // Any vertex of a triple, or any inscribed-angle test on a
        // noncollinear quadruple, gives an equivalent statement.
        auto ids=g.points();
        int anchors=g.kind==Collinear?2:3;
        for (int k=0;k<3;k++) {
            System rows;
            Ids v(ids.begin(),ids.begin()+anchors);
            for (int i=anchors;i<int(ids.size());i++) {
                v.push_back(ids[i]);
                rows.push_back(p.relation(g.kind==Collinear?"collinear":"cyclic",v));
                v.pop_back();
            }
            systems.push_back(move(rows));
            if (int(ids.size())!=anchors+1) break;
            rotate(ids.begin()+(anchors==3),ids.end()-1,ids.end());
        }
    } else {
        System terms;
        for (int i=0;i<int(g.terms.size());i++) {
            auto& t=g.terms[i];
            if (g.kind==Angle) terms.push_back(p.turn(t));
            else {
                Row r{{p.line(t[0],t[1]),1}};
                if (i>=g.split) r[-1]=-1;
                terms.push_back(move(r));
            }
        }
        // One comparison per other class suffices. Vary the anchor for
        // small systems to accommodate a different ordering of terms.
        int anchors=terms.size()<=2 || terms.size()>16?1:int(terms.size());
        for (int a=0;a<anchors;a++) {
            System rows;
            for (int i=0;i<int(terms.size());i++) if (i!=a)
                rows.push_back(difference(terms[i],terms[a]));
            systems.push_back(move(rows));
        }
    }
    return systems;
}

pair<vector<Row>,vector<Row>> EquivalenceIndex::normalize(const System& rows) const {
    vector<pair<Row,Row>> sorted;
    auto residue=[&](const Row& r) {
        Row key=p.angles.normalForm(r);
        if (key.contains(-1)) {
            if (key.at(-1)%2) key[-1]=1;
            else key.erase(-1);
        }
        return key;
    };
    for (auto& r:rows) {
        // Reduce both signs separately: integral pivots can have nonzero
        // residues. Never normalize a direction equation by division.
        Row opposite=scaled(r,-1);
        auto a=residue(r),b=residue(opposite);
        if (b<a) sorted.emplace_back(move(b),move(opposite));
        else sorted.emplace_back(move(a),r);
    }
    ranges::sort(sorted);
    System key,witness;
    for (auto& [k,r]:sorted) {
        key.push_back(move(k));
        witness.push_back(move(r));
    }
    return {move(key),move(witness)};
}

int EquivalenceIndex::classify(const Group& group) {
    // Keep individual tangencies until Report::groupedEntries can use
    // marked contacts from every trial, including hidden proved claims.
    if (tangency(group.kind)) return next++;
    if (group.kind==Length) {
        auto key=affineKey(group);
        if (key.empty()) return next++;
        auto [it,fresh]=lengths.try_emplace(move(key),next);
        if (fresh) next++;
        return it->second;
    }
    vector<pair<System,System>> forms;
    int id=-1;
    for (auto& rows:equations(group)) {
        auto [key,witness]=normalize(rows);
        // A zero remainder can still fail the certificate bound. Never
        // put all such unknown statements in a single class.
        if (ranges::any_of(key,[](auto& r){return r.empty();})) continue;
        if (id<0) for (auto& entry:angular[key]) {
            bool ok=true;
            for (size_t i=0;i<witness.size();i++) {
                auto& r=entry.equations[i];
                if (!p.angles.proves(difference(witness[i],r)) &&
                    !p.angles.proves(difference(witness[i],scaled(r,-1)))) {
                    ok=false;
                    break;
                }
            }
            if (ok) { id=entry.id; break; }
        }
        forms.emplace_back(move(key),move(witness));
    }
    if (id<0) id=next++;
    for (auto& [key,witness]:forms)
        angular[key].push_back({id,move(witness)});
    return id;
}
} // namespace geo
