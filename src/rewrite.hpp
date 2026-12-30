#pragma once
#include "scene.hpp"

namespace geo {
struct Expression {
    string op; // A leaf is a variable.
    vector<Expression> args;
};
struct Rewrite { Expression from,to; };
struct Rewrites {
    map<string,vector<Rewrite>> byOperation;
    bool apply(Scene&,int target,set<int>& inputHelpers) const;
};
Rewrites readRewrites(const string& folder);
bool chooseAnchors(Scene&,int,Ids);
bool improve(Scene&,int target,const string& op,const Ids& args);
Ids operands(const string&,Ids);
} // namespace geo
