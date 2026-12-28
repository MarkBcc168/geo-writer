#pragma once
#include "scene.hpp"
#include <functional>
#include <deque>

namespace geo {
struct Atom { string name, vars; };
struct Rule {
    string name;
    vector<Atom> when;
    string op,unequal;
    vector<string> terms;
    bool sampled=false;
};
using Binding=array<int,26>;
using Rules=vector<Rule>;
Rules readRules(const string& folder);

class Matcher {
    struct Fact { string name; Ids args; int reason; };
    const Rules& rules;
    deque<Fact> facts;
    size_t cursor=0;
    struct Trigger { int rule; Ids order; };
    map<string,vector<Trigger>> triggers;
    map<tuple<string,int,int>,Ids> index;
    map<pair<string,Ids>,size_t> seen;
    using Callback=function<void(const Rule&,const Binding&,const Ids&)>;
    void join(const Rule&,const Ids& order,int pos,const Binding&,Ids&,const Callback&) const;
public:
    explicit Matcher(const Rules&);
    void put(string name,Ids args,int reason);
    void run(const Callback&);
};
} // namespace geo
