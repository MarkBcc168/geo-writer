#include "prover.hpp"

namespace geo {
template<class F>
static void combinations(const Ids& pool,int count,F visit,Ids picked={},int start=0) {
    if (!count) { visit(picked); return; }
    for (int i=start;i+count<=int(pool.size());i++) {
        picked.push_back(pool[i]);
        combinations(pool,count-1,visit,picked,i+1);
        picked.pop_back();
    }
}

// Reduce each displacement in the affine quotient, then hash by its
// one-dimensional span. This covers arbitrary rational scale factors.
void Prover::affineDirections() {
    if (lastRank==affine.rows.size()) return;
    lastRank=affine.rows.size();
    map<Row,pair<int,int>> representatives;
    for (int a:pts) for (int b:pts) if (a<b) {
        Row delta{{a,1},{b,-1}};
        auto reduced=affine.normalForm(delta);
        if (reduced.empty()) continue;
        int coeff=reduced.begin()->second;
        Row key;
        accumulate(key,reduced,inverse(coeff));
        int l=line(a,b);
        auto [it,fresh]=representatives.try_emplace(key,l,coeff);
        if (fresh) continue;
        auto [other,scale]=it->second;
        auto v=ends(other);
        int ratio=field(1LL*coeff*inverse(scale));
        add(delta,v[0],-ratio);
        add(delta,v[1],ratio);
        int why=check(affine,delta,g.format("vector",{a,b})+" = "+to_string(ratio)+
                      "*"+g.format("vector",v)+" (mod "+to_string(prime)+")");
        if (why) equation(angles,{{l,1},{other,-1}},why);
    }
}

void Prover::scan() {
    affineDirections();
    for (auto& group:groups) {
        auto& terms=group.terms;
        if (group.kind==Collinear || group.kind==Cyclic) {
            Ids ids;
            for (auto& t:terms) if (active[t[0]]) ids.push_back(t[0]);
            if (group.kind==Cyclic) {
                combinations(ids,4,[&](const Ids& v){
                    if (!known.contains({"cyclic",v}))
                        if (int why=cyclic(v)) fact("cyclic",v,why);
                });
            } else combinations(ids,3,[&](const Ids& v){
                if (known.contains({"col",v})) return;
                auto w=v;
                for (int i=0;i<3;i++) {
                    if (int why=check(angles,turn(w),"collinear directions")) {
                        fact("col",v,why); break;
                    }
                    rotate(w.begin(),w.begin()+1,w.end());
                }
            });
        } else if (group.kind==Length) {
            for (auto& u:terms) if (included(u)) for (auto& v:terms) if (u<v && included(v)) {
                int a=u[0],b=u[1],c=v[0],d=v[1];
                Ids pair{a,b,c,d};
                if (!known.contains({"eq",pair})) {
                    if (int why=equal(line(a,b),line(c,d))) fact("eq",pair,why);
                    else for (int sign:{1,-1}) {
                        Row r;
                        add(r,a,1); add(r,b,-1); add(r,c,sign); add(r,d,-sign);
                        if (int id=check(affine,r,"equal vectors")) {
                            fact("eq",pair,id);
                            fact("parallel",pair,id);
                            break;
                        }
                    }
                }
                if (a==c || a==d || b==c || b==d) {
                    // Test both bisector configurations involving this isosceles candidate.
                    int x=a==c || a==d?a:b, y=a==x?b:a,z=c==x?d:c;
                    // On a straight line both base angles vanish for
                    // every X, so they cannot certify a midpoint.
                    if (!trueGoal(g,{"collinear",{x,y,z}}))
                        if (int id=check(angles,{{line(x,y),1},{line(x,z),1},{line(y,z),-2}},
                                     "equal base angles")) fact("iso",{x,y,z},id);
                    auto bisector=[&](int vertex,int through) {
                        auto w=g.p(through)-g.p(vertex);
                        auto product=(g.p(y)-g.p(vertex))*(g.p(z)-g.p(vertex))/(w*w);
                        if (!close(product.imag()/abs(product))) return;
                        Row r{{line(vertex,through),2},{line(vertex,y),-1},{line(vertex,z),-1}};
                        if (int id=check(angles,r,"angle bisector"))
                            fact("bisect",{y,vertex,z,through},id);
                    };
                    for (int t:pts) if (t!=x && t!=y && t!=z) {
                        bisector(x,t);
                        bisector(t,x);
                    }
                    if (trueGoal(g,{"midpoint",{x,y,z}}))
                        if (int id=check(affine,relation("midpoint",{x,y,z}),"affine midpoint"))
                            fact("mid",{x,y,z},id);
                }
            }
        } else if (group.kind==Direction) {
            scanDirections(group);
        } else if (group.kind==Angle && !group.right) {
            // Only instantiate shared-endpoint angle pairs which can take
            // part in the two-angle spiral similarity rule.
            for (auto& u:terms) if (included(u)) for (auto& v:terms) if (u<v && included(v)) {
                // For an orientation-reversing similarity XAB ~ XCD,
                // the common endpoint is at opposite ends of the terms.
                for (int end:{0,2}) if (u[end]==v[2-end]) {
                    int x=u[end],a=u[1],b=u[2-end],c=v[1],d=v[end];
                    if (a==c || a==d || b==c || b==d) continue;
                    if (!trueGoal(g,{"angle",{x,b,a,c,d,x}})) continue;
                    if (known.contains({"indirect",{x,a,b,c,d}}) &&
                        known.contains({"indirect",{x,b,a,d,c}}) &&
                        known.contains({"indirect",{x,c,d,a,b}}) &&
                        known.contains({"indirect",{x,d,c,b,a}})) continue;
                    int p=check(angles,difference(turn(u),turn(v)),"opposite angles");
                    if (!p) continue;
                    int q=check(angles,difference(turn({x,b,a}),turn({c,d,x})),"opposite angles");
                    if (!q) continue;
                    int id=step("indirect AA similarity",{p,q});
                    fact("indirect",{x,a,b,c,d},id);
                    fact("indirect",{x,b,a,d,c},id);
                    fact("indirect",{x,c,d,a,b},id);
                    fact("indirect",{x,d,c,b,a},id);
                }
                for (int end:{0,2}) if (u[end]==v[end]) {
                    int x=u[end],a=u[1],b=u[2-end],c=v[1],d=v[2-end];
                    if (a==c || a==d || b==c || b==d) continue;
                    if (!trueGoal(g,{"angle",{x,b,a,x,d,c}})) continue;
                    if (known.contains({"turn",{x,a,b,c,d}}) &&
                        known.contains({"turn",{x,c,d,a,b}})) continue;
                    if (int why=check(angles,difference(turn(u),turn(v)),"equal angles")) {
                        fact("turn",{x,a,b,c,d},why);
                        fact("turn",{x,c,d,a,b},why);
                    }
                }
            }
        }
    }
    for (const auto& v:rightCandidates) if (!known.contains({"right",v})) {
        if (int why=check(angles,relation("right",v),"right angle")) fact("right",v,why);
    }
}

// Numerical candidates are fixed for the entire proof scope.
void Prover::indexCandidates() {
    // The detector reports only the first segment on a line. Rule variables
    // can require any other endpoints, including two nonrepresentatives.
    for (auto& group:groups) if (group.kind==Collinear) {
        auto& t=group.terms;
        auto& alternatives=segments[{t[0][0],t[1][0]}];
        for (auto& a:t) for (auto& b:t)
            if (a[0]<b[0] && active[a[0]] && active[b[0]])
                alternatives.push_back({a[0],b[0]});
    }
    for (int k:g.ofType('C')) if (active[k]) for (int o:pts)
        if (close(abs(g.p(o)-g.obj[k].value[0].p))) centerCandidates.emplace_back(o,k);
    for (int b:pts) for (int a:pts) if (a!=b) for (int c:pts) if (a<c && c!=b) {
        auto u=g.p(a)-g.p(b),v=g.p(c)-g.p(b);
        if (close(dot(u,v)/(abs(u)*abs(v)))) rightCandidates.push_back({a,b,c});
    }
}

void Prover::scanDirections(const Group& group) {
    auto each=[&](const Ids& term,auto visit) {
        auto it=segments.find(term);
        if (it!=segments.end()) {
            for (auto& pair:it->second) visit(pair);
        } else if (included(term)) visit(term);
    };
    for (int i=0;i<int(group.terms.size());i++)
        for (int j=i+1;j<int(group.terms.size());j++) {
            string kind=i<group.split && j>=group.split?"perp":"parallel";
            each(group.terms[i],[&](const Ids& u){
                each(group.terms[j],[&](const Ids& v){
                    auto& a=min(u,v);
                    auto& b=max(u,v);
                    Ids args{a[0],a[1],b[0],b[1]};
                    if (known.contains({kind,args})) return;
                    if (int why=check(angles,relation(kind,args),"directions")) fact(kind,args,why);
                });
            });
        }
}

// Partition terms by proved equivalence. A reduced row is a lookup key
// only. Check the actual certificate before joining two classes.
vector<Ids> Prover::partitions(const Group& group) const {
    map<Row,Ids> buckets;
    vector<Ids> result;
    vector<Row> forms;
    for (int i=0;i<int(group.terms.size());i++) {
        auto& t=group.terms[i];
        Row r,key;
        int l=line(t[0],t[1]);
        if (group.kind==Length) key[root(l)]=1;
        else {
            if (group.kind==Angle) r=turn(t);
            else {
                r[l]=1;
                if (i>=group.split) r[-1]=-1;
            }
            key=angles.normalForm(r);
            key.erase(-1);
        }
        auto& bucket=buckets[key];
        int index=-1;
        for (int j:bucket) if (group.kind==Length || angles.proves(difference(r,forms[j]))) {
            index=j; break;
        }
        if (index<0) {
            index=result.size();
            bucket.push_back(index);
            forms.push_back(move(r));
            result.emplace_back();
        }
        result[index].push_back(i);
    }
    return result;
}
} // namespace geo
