#pragma once
#include "prover.hpp"
#include <tuple>

namespace geo {
// Trial-local IDs are reusable. Intern construction expressions in a shared
// catalog so every printed name has a single definition across the run.
class Report {
    Scene catalog{Options{},0};
    map<pair<string,Ids>,int> constructions;
    set<pair<Kind,vector<Ids>>> seen;
    set<int> used;
    // Preserve discovery order within each symmetry, unused count and marker class.
    map<tuple<bool,size_t,bool,long long>,vector<string>> buckets;
    Ids registerObjects(const Scene&);
public:
    void collect(const Scene&,const Rules&);
    void print() const;
    void writeGraph(ostream&) const;
};
} // namespace geo
