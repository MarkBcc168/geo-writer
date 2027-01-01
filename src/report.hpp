#pragma once
#include "prover.hpp"
#include <tuple>

namespace geo {
// Trial-local IDs are reusable. Intern construction expressions in a shared
// catalog so every printed name has a single definition across the run.
class Report {
    Scene catalog{Options{},0};
    map<pair<string,Ids>,int> constructions;
    struct Entry {
        string text;
        vector<Ids> curves;
        Ids dependencies;
        bool proved=false;
    };
    using Families=vector<vector<const Entry*>>;
    // Independent union-find forests for each marked point. Only exact
    // catalog IDs enter the proof index, never sampled curve numbers.
    struct Directions {
        map<int,int> parent;
        int root(int) const;
        void join(int,int);
    };
    struct Curve {
        char type;
        array<Shape,samples> values{};
        set<int> members;
    };
    // Alias IDs are only for presentation. Proofs stay with the
    // original description, never with a numerical match.
    vector<Curve> curves;
    map<Ids,int> alias;
    map<Ids,set<int>> certified;
    multimap<double,int> byPosition;
    set<int> invalid;
    set<tuple<Kind,vector<Ids>,bool>> seen;
    int curveId(const Ids&);
    void record(const Scene&,const Group&,const Ids&,Prover&);
    map<int,Directions> directions;
    bool showEquivalents=false;
    Families groupedEntries() const;
    void writeEntries(ostream&,const Families&,bool includeDefiningCurves=false) const;
    // Preserve discovery order within each symmetry, unused count and marker class.
    map<tuple<bool,size_t,bool,long long>,vector<Entry>> buckets;
    Ids registerObjects(const Scene&);
public:
    void collect(Scene&,const Rules&);
    void print() const;
    void writeGraph(ostream&) const;
};
} // namespace geo
