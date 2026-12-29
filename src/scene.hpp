#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace geo {
using namespace std;
using Ids = vector<int>;
using Point = complex<double>;
constexpr int samples = 5;
constexpr double eps = 1e-8;
inline double dot(Point a, Point b) { return real(conj(a)*b); }
inline double cross(Point a, Point b) { return imag(conj(a)*b); }
inline bool close(double a, double b = 0) { return abs(a-b) < eps*(1+abs(a)+abs(b)); }

struct Shape {
    Point p; // point, anchor or center
    Point d{}; // unit direction for lines
    double r = 0;
    Point project(Point x) const { return p + d*dot(x-p,d); }
};
struct Object {
    string name, op;
    Ids args;
    char type;
    int depth, twin = -1;
    array<Shape,samples> value{};
};
inline int depthOf(const vector<Object>& objects,char type,const Ids& args) {
    int depth=0;
    for (int i:args) depth=max(depth,objects[i].depth);
    return depth+(type=='P');
}
Shape evaluate(const string&,Shape,Shape,Shape);
bool valid(char type,const Shape& value);
bool incident(Point p,char type,const Shape& curve);
bool same(char type,Shape a,Shape b);
struct Options {
    uint64_t seed = 1;
    int trials = 1, points = 50, bound = 10000;
    bool proof = false, easy = false, symmetric = false, local = false;
    bool showBash=true, sortBash=true;
    double depthPenalty=3;
    int minimumBash=0;
    bool showEquivalents = false;
    bool filterGeneralizationsA=false, filterGeneralizationsB=false;
    int mixedCircles=64;
    string tangencies="mixed";
    string swap, rules = "rules", simplifications = "simplifications";
    set<string> disabled, disabledCoincidences;
};
struct Goal { string kind; Ids ids; };
struct Invalid {}; // a degenerate construction, retry during generation

// Signature is output type followed by input types.
extern const map<string,std::array<string,3>> tools;
struct Rewrites;
struct Scene {
    Options opt;
    mt19937_64 rng;
    vector<Object> obj;
    map<string,int> names;
    vector<Goal> goals;
    string start;
    int roots = 0, initial = 0;

    explicit Scene(Options options, uint64_t seed): opt(options), rng(seed) {}
    Point p(int i,int s=0) const { return obj[i].value[s].p; }
    bool on(int i,int j) const;
    int add(string op,Ids a,string name = {});
    void parse(istream&);
    void variable(string name,Ids args);
    bool general=false;
    bool independent(int i) const { return i<roots || obj[i].op=="point"; }
    string symmetries() const;
    void generate();
    void simplify(const Rewrites&);
    void identifyTwins();
    Ids ofType(char type) const;
    Ids closure(Ids ids) const;
    string format(string op,const Ids& a, const int depth=0) const;
    string definition(int id) const;
private:
    void rewriteDefinitions(const Rewrites&);
    bool replays() const;
    void parseOnce(istream& input,int& number);
    void base(string kind,vector<string> labels);
    void applySymmetry();
    set<int> excluded;
    int pick(const Ids&);
    int construct(const string&);
    void mirror(int id);
};
vector<string> tokens(string line);
} // namespace geo
