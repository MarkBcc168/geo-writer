#pragma once
#include "prover.hpp"

namespace geo {
// Trial-local IDs are reusable. Intern construction expressions in a shared
// catalog so every printed name has a single definition across the run.
class Report {
    Scene catalog{Options{},0};
    map<pair<string,Ids>,int> constructions;
    set<pair<Kind,vector<Ids>>> seen;
    set<int> used;
    vector<string> lines;
    Ids registerObjects(const Scene&);
public:
    void collect(const Scene&,const Rules&);
    void print() const;
};
} // namespace geo
