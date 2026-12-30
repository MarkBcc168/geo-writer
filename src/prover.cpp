#include "prover.hpp"
#include <numbers>

namespace geo {
int Prover::step(string text,Ids parents) {
    if (!g.opt.proof) return ++nextReason;
    steps.push_back({move(text),move(parents)});
    return int(steps.size())-1;
}
int Prover::explanation(string text,const Row& reasons) {
    if (!g.opt.proof) return 1;
    Ids parents;
    for (auto [id,c]:reasons) {
        parents.push_back(id);
        text+=" "+to_string(c)+"*["+to_string(id)+"]";
    }
    return step(text,parents);
}
void Prover::print(int id) const {
    set<int> used{id};
    for (int i=id;i>0;i--) if (used.contains(i))
        used.insert(steps[i].parents.begin(),steps[i].parents.end());
    for (int i:used) {
        cout<<"  ["<<i<<"] "<<steps[i].text;
        if (!steps[i].parents.empty() && steps[i].text.find("*[")==string::npos) {
            cout<<" from";
            for (int j:steps[i].parents) cout<<" ["<<j<<"]";
        }
        cout<<'\n';
    }
}
string Prover::variable(int i,bool direction) const {
    if (i==-1) return "90";
    if (i>=size) return g.format("dir",ends(i));
    return direction?"dir("+g.obj[i].name+")":g.obj[i].name;
}
int Prover::check(const Basis& basis,Row row,string label) {
    auto r=basis.reduce(move(row));
    if (!basis.valid(r)) return 0;
    return explanation(label,r.reasons);
}
void Prover::equation(Basis& basis,Row row,int why) {
    if (row.empty()) return;
#ifdef GEO_CHECK
    for (int s=0;s<samples;s++) {
        Point sum{};
        for (auto [i,c]:row) {
            if (!basis.bound) sum+=double(c)*g.p(i,s);
            else if (i==-1) sum+=std::numbers::pi*c/2;
            else if (i<size) sum+=arg(g.obj[i].value[s].d)*c;
            else sum+=arg(g.p(ends(i)[0],s)-g.p(ends(i)[1],s))*c;
        }
        if (basis.bound?abs(sin(sum.real()))>1e-6:abs(sum)>1e-6) {
            for (auto [i,c]:row) cerr<<c<<"*"<<variable(i,basis.bound)<<" ";
            throw logic_error("invalid equation");
        }
    }
#endif
    if (g.opt.proof) {
        string text=basis.bound?"angle mod 180:":"vector:";
        for (auto [i,c]:row) text+=" "+to_string(c)+"*"+variable(i,basis.bound);
        why=step(text+" = 0",{why});
    } else if (basis.bound) why=step(""); // independent certificate coefficient
    if (basis.insert(row,why)) changed=true;
}
void Prover::projection(int l,Row r,int why) {
    if (g.opt.proof) {
        string text="project along "+variable(l,true)+":";
        for (auto [i,c]:r) text+=" "+to_string(c)+"*"+variable(i,false);
        why=step(text+" = 0",{why});
    }
    projections.push_back({l,move(r),why});
    changed=true;
}
int Prover::root(int i) const {
    while (parent.contains(i)) i=parent.at(i);
    return i;
}
int Prover::equal(int i,int j) {
    if (root(i)!=root(j)) return 0;
    if (!g.opt.proof) return 1;
    Ids proof;
    for (int v:{i,j}) while (parent.contains(v)) {
        proof.push_back(link.at(v));
        v=parent.at(v);
    }
    auto a=ends(i),b=ends(j);
    return step(g.format("equal",{a[0],a[1],b[0],b[1]})+" by transitivity",proof);
}
Row Prover::turn(const Ids& a) const {
    Row r;
    add(r,line(a[1],a[2]),1);
    add(r,line(a[0],a[1]),-1);
    return r;
}
Row Prover::relation(const string& kind,const Ids& v) const {
    int a=v[0],b=v[1],c=v[2];
    Row r;
    if (kind=="midpoint") {
        add(r,a,2); add(r,b,-1); add(r,c,-1);
    } else if (kind=="collinear" || kind=="right") {
        r=turn(v);
        if (kind=="right") add(r,-1,-1);
    } else if (kind=="angle") r=difference(turn(v),turn({v[3],v[4],v[5]}));
    else if (kind=="cyclic") r=difference(turn(v),turn({a,v[3],c}));
    else {
        add(r,line(a,b),1); add(r,line(c,v[3]),-1);
        if (kind=="perpendicular" || kind=="perp") add(r,-1,-1);
    }
    return r;
}
int Prover::cyclic(const Ids& v) {
    Ids order=v;
    for (int i=0;i<3;i++) {
        if (int why=check(angles,relation("cyclic",order),"converse inscribed angles"))
            return why;
        rotate(order.begin()+1,order.begin()+2,order.end());
    }
    return 0;
}
Ids Prover::provedMembers(int curve) const {
    if (auto it=incidence.find(curve);it!=incidence.end()) return it->second;
    Ids result;
    if (auto it=circles.find(curve);it!=circles.end())
        for (auto [p,_]:it->second.members) result.push_back(p);
    return result;
}

int Prover::prove(const Goal& goal) {
    auto& [kind,v]=goal;
    if (!trueGoal(g,goal)) return 0;
    if (kind=="tangent_line" || kind=="tangent_circle") return proveTangency(goal);
    if (kind=="parallel") {
        int x=line(v[0],v[1]),y=line(v[2],v[3]);
        if (auto it=chordParallels.find(minmax(x,y));it!=chordParallels.end()) return it->second;
    }
    if (kind=="equal") return equal(line(v[0],v[1]),line(v[2],v[3]));
    if (kind=="cyclic") return cyclic(v);
    return check(kind=="midpoint"?affine:angles,relation(kind,v),g.format(kind,v));
}
bool Prover::included(const Ids& v) const {
    return ranges::all_of(v,[&](int i){return active[i];});
}

Prover::Prover(const Scene& scene,const vector<Group>& found,const Rules& rules,Ids scope)
    :g(scene),groups(found),active(g.obj.size(),scope.empty()),size(g.obj.size()),match(rules) {
    angles.bound=g.opt.bound;
    affine.trackReasons=g.opt.proof;
    for (int i:scope) active[i]=1;
    for (int i:g.ofType('P')) if (active[i]) pts.push_back(i);
    if (g.start=="cyclic_quadrilateral" && included({0,1,2,3}))
        fact("cyclic",{0,1,2,3},step(g.start));
    if (g.start=="triangle_side" && included({1,2,3})) fact("col",{1,2,3},step(g.start));
    for (int i=g.roots;i<size;i++) if (active[i]) seed(i);
    indexCandidates();
    while (changed) {
        changed=false;
        match.run([&](auto& r,auto& b,auto& proof){apply(r,b,proof);});
        scan();
        identifyCenters();
        propagateTangencies();
        compareBisectors();
        project();
        if (!changed) congruence();
    }
}
} // namespace geo
