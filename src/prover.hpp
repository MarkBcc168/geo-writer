#pragma once
#include "detect.hpp"
#include "linear.hpp"
#include "rules.hpp"

namespace geo {
struct Step { string text; Ids parents; };
struct Projection { int axis; Row row; int reason; };
class Prover {
    friend class EquivalenceIndex;
    const Scene& g;
    const vector<Group>& groups;
    Ids active,pts;
    int size;
    Matcher match;
    Basis angles,affine;
    vector<Projection> projections;
    vector<Step> steps{{}};
    int nextReason=0;
    vector<Ids> rightCandidates;
    struct Similarity { int x,a,b,c,d; bool indirect; };
    vector<Similarity> similarities;
    map<Ids,vector<Ids>> segments;
    struct CircleFacts {
        map<int,int> members;
        vector<array<int,3>> tangents,diameters;
        int center=-1,centerReason=0;
    };
    map<int,CircleFacts> circles;
    vector<pair<int,int>> centerCandidates;
    void indexCandidates();
    void identifyCenters();
    void scanDirections(const Group&);
    set<Ids> processedFrames;
    set<pair<string,Ids>> known;
    map<int,int> parent,link;
    Ids incircles;
    map<int,Ids> incidence,linesThrough;
    map<pair<int,int>,int> onReason;
    struct TangentDirection { Row row; Ids reasons; };
    vector<TangentDirection> tangentDirections(int curve,int p) const;
    struct Contact { int point,reason; };
    map<pair<int,int>,Contact> circleContacts;
    map<pair<int,int>,int> contacts;
    map<pair<int,int>,int> unmarked;
    vector<pair<int,int>> missingMembers;
    void recoverIncidences();
    void propagateTangencies();
    map<pair<int,int>,int> chordParallels;
    int chordContact(int a,int b,int p,int proof);
    void compareTangents(int a,int b,int p);
    int proveTangency(const Goal&);
    bool changed=true;

    int line(int a,int b) const {
        auto id=(min(a,b)+1LL)*size+max(a,b);
        if (id>numeric_limits<int>::max()) throw length_error("line ID exceeds representable range");
        return int(id);
    }
    Ids ends(int l) const { return {l/size-1,l%size}; }
    string variable(int i,bool direction) const;
    int step(string text,Ids parents={});
    int explanation(string text,const Row& reasons);
    int check(const Basis&,Row,string);
    void equation(Basis&,Row,int);
    void projection(int,Row,int);
    void fact(string,Ids,int);
    void apply(const Rule&,const Binding&,const Ids&);
    void seed(int);
    void scan();
    void affineDirections();
    map<Ids,int> bisectors;
    void compareBisectors();
    void congruence();
    size_t lastRank=0;
    void project();
    void scaledReflections(int axis,const array<Basis,2>&,
                           const vector<array<int,2>>& values);
    int root(int) const;
    int equal(int,int);
    Row turn(const Ids& a) const;
    Row relation(const string&,const Ids&) const;
    int cyclic(const Ids&);
    bool included(const Ids&) const;
public:
    Prover(const Scene&,const vector<Group>&,const Rules&,Ids scope={});
    Ids provedMembers(int curve) const;
    // (point, curve, curve) with a proof of the marked contact.
    vector<array<int,3>> markedTangencies() const;
    int prove(const Goal&);
    void print(int) const;
    vector<Ids> partitions(const Group&) const;
};
} // namespace geo
