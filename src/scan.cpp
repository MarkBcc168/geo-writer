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

void Prover::scan() {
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
            for (int i=0;i<int(terms.size());i++) if (included(terms[i]))
                for (int j=i+1;j<int(terms.size());j++) if (included(terms[j])) {
                    Ids v{terms[i][0],terms[i][1],terms[j][0],terms[j][1]};
                    string k=i<group.split && j>=group.split?"perp":"parallel";
                    if (int why=check(angles,relation(k,v),"directions")) fact(k,v,why);
                }
        } else if (group.kind==Angle && !group.right) {
            // Only instantiate shared-endpoint angle pairs which can take
            // part in the two-angle spiral similarity rule.
            for (auto& u:terms) if (included(u)) for (auto& v:terms) if (u<v && included(v)) {
                for (int end:{0,2}) if (u[end]==v[end]) {
                    int x=u[end],a=u[1],b=u[2-end],c=v[1],d=v[2-end];
                    if (a==c || a==d || b==c || b==d) continue;
                    if (!trueGoal(g,{"angle",{x,b,a,x,d,c}})) continue;
                    if (int why=check(angles,difference(turn(u),turn(v)),"equal angles")) {
                        fact("turn",{x,a,b,c,d},why);
                        fact("turn",{x,c,d,a,b},why);
                    }
                }
            }
        }
    }
    // A single right angle or bisector need not belong to an angle group.
    for (int b:pts) for (int a:pts) if (a!=b) for (int c:pts) if (a<c && c!=b) {
        auto u=g.p(a)-g.p(b),v=g.p(c)-g.p(b);
        if (close(dot(u,v)/(abs(u)*abs(v)))) {
            if (int why=check(angles,relation("right",{a,b,c}),"right angle"))
                fact("right",{a,b,c},why);
        }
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
            key=angles.reduce(r).remainder;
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
