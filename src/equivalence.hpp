#pragma once
#include "prover.hpp"
#include <unordered_map>

namespace geo {
// Each index belongs to a single proof closure. Its IDs are local to the
// report batch. An equation set represents a conjunction, never a choice.
class EquivalenceIndex {
    using System=vector<Row>;
    struct Entry { int id; System equations; };
    struct Hash {
        size_t operator()(const System& system) const {
            size_t seed=system.size();
            auto mix=[&](size_t value){
                seed^=value+0x9e3779b9u+(seed<<6)+(seed>>2);
            };
            for (auto& row:system) {
                mix(row.size());
                for (auto [i,c]:row) { mix(i); mix(c); }
            }
            return seed;
        }
    };
    const Prover& p;
    unordered_map<System,vector<Entry>,Hash> angular;
    unordered_map<System,int,Hash> lengths;
    int next=0;

    System affineKey(const Group&) const;
    vector<System> equations(const Group&) const;
    pair<System,System> normalize(const System&) const;
public:
    explicit EquivalenceIndex(const Prover& prover):p(prover) {}
    int classify(const Group&);
};
} // namespace geo
