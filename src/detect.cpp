#include "detect.hpp"
#include <unordered_map>

namespace geo {
Ids Group::points() const {
    set<int> ids;
    for (auto& term:terms) ids.insert(term.begin(),term.end());
    return {ids.begin(),ids.end()};
}

// Squared unit directions represent unoriented lines modulo pi.
static Point dir(Point d) { return squaredDirection(d); }
static Point phase(Point a,Point b,Point c) { return dir(c-b)*conj(dir(a-b)); }

bool trueGoal(const Scene& g,const Goal& goal) {
    auto& [kind,a]=goal;
    if (kind=="tangent_line" || kind=="tangent_circle") {
        bool line=kind=="tangent_line";
        if (a.size()!=2 || g.obj[a[0]].type!=(line?'L':'C') || g.obj[a[1]].type!='C') return false;
        for (int s=0;s<samples;s++)
            if (!touches(g.obj[a[0]].value[s],g.obj[a[1]].value[s],line)) return false;
        return true;
    }
    for (int s=0;s<samples;s++) {
        auto p=[&](int i){return g.p(a[i],s);};
        auto d=[&](int i,int j){return dir(p(i)-p(j));};
        Point x=p(0),y=p(1),z=p(2);
        if (kind=="eq") { if (!close(abs(x-y),abs(z-p(3)))) return false; continue; }
        if (kind=="midpoint") { if (!close(abs(2.*x-y-z))) return false; }
        else if (kind=="collinear" || kind=="col") { if (!close(abs(d(0,1)-d(0,2)))) return false; }
        else if (kind=="cyclic") {
            if (close(abs(d(0,1)-d(0,2))) ||
                !close(abs(phase(x,y,z)-phase(x,p(3),z)))) return false;
        } else if (kind=="angle") {
            if (!close(abs(phase(x,y,z)-phase(p(3),p(4),p(5))))) return false;
        } else if (kind=="equal") {
            if (!close(abs(x-y),abs(z-p(3)))) return false;
        } else if (!close(abs(d(0,1)-(kind=="parallel"?1.:-1.)*d(2,3)))) return false;
    }
    return true;
}

namespace {
using Term=array<int,3>;
struct Entry {
    Term t;
    int next, cell, group=-1;
};
// Store only representatives in the hash chains. Probe adjacent cells so
// rounding at a cell boundary cannot split an otherwise identical key.
struct Index {
    vector<int> head;
    vector<Entry> entries;
    vector<vector<Term>> matches;

    // Contiguous chains keep the cubic searches free of per-key allocations.
    // The mask only selects a chain. Compare the full cell and all samples.
    explicit Index(size_t expected) {
        expected=min(expected,size_t(1)<<23);
        size_t capacity=16;
        while (capacity<expected) capacity*=2;
        head.assign(capacity,-1);
        entries.reserve(expected);
    }
    int& chain(int cell) { return head[size_t(cell)&(head.size()-1)]; }

    template<class Equal>
    void insert(double key,Term t,Equal equal) {
        int cell=int(llround(key*1e7));
        for (int k=cell-1;k<=cell+1;k++) {
            for (int i=chain(k);i>=0;i=entries[i].next) {
                auto& e=entries[i];
                if (e.cell!=k || !equal(e.t)) continue;
                if (e.group<0) {
                    e.group=matches.size();
                    matches.push_back({e.t});
                }
                matches[e.group].push_back(t);
                return;
            }
        }
        int& h=chain(cell);
        if (entries.size()>size_t(numeric_limits<int>::max()))
            throw length_error("coincidence index exceeds representable range");
        entries.push_back({t,h,cell});
        h=int(entries.size()-1);
    }
};
double key(Point z) { return z.real()+.417*z.imag(); }
Point direction(const Scene& g,Term t,int s) {
    return dir(g.p(t[0],s)-g.p(t[1],s));
}
Point center(const Scene& g,Term t,int s) {
    Point x=g.p(t[0],s),u=g.p(t[1],s)-x,v=g.p(t[2],s)-x;
    return x+Point(0,1)*(norm(v)*u-norm(u)*v)/(2*cross(u,v));
}
template<class F> bool every(F check) {
    for (int s=0;s<samples;s++) if (!check(s)) return false;
    return true;
}
} // namespace

vector<Group> detect(const Scene& g,const Ids& pts) {
    if (pts.size()<3) return {};
    size_t n=pts.size(),pairs=n*(n-1)/2,triples=pairs*(n-2)/3;
    bool cyclic=g.opt.proof || !g.opt.disabledCoincidences.contains("cyclic");
    Index lengths(pairs),dirs(pairs),circles(cyclic?triples:0);
    // Reuse each arm across all triples at its vertex. Index by the
    // active points only, including in a restricted proof scope.
    vector<size_t> index(g.obj.size());
    for (size_t i=0;i<n;i++) index[pts[i]]=i;
    bool needAngles=g.opt.proof || !g.opt.disabledCoincidences.contains("angle");
    vector<array<Point,samples>> arms(cyclic || needAngles?pairSlots(n):0);
    auto arm=[&](int a,int b) -> auto& { return arms[index[a]*n+index[b]]; };
    if (!arms.empty()) {
        for (int a:pts) for (int b:pts) if (a<b)
            for (int s=0;s<samples;s++) arm(a,b)[s]=arm(b,a)[s]=direction(g,{a,b},s);
    }
    auto angle=[&](Term t,int s) {
        return arm(t[1],t[2])[s]*conj(arm(t[1],t[0])[s]);
    };
    vector<Group> out;
    for (int a:pts) for (int b:pts) if (a<b) {
        Term ab{a,b};
        Point z=direction(g,ab,0);
        dirs.insert(key(z*z),ab,[&](Term t){
            double sign=dot(z,direction(g,t,0))>0?1:-1;
            return every([&](int s){return close(abs(direction(g,ab,s)-sign*direction(g,t,s)));});
        });
        lengths.insert(log(abs(g.p(a)-g.p(b))),ab,[&](Term t){
            return every([&](int s){
                return close(abs(g.p(a,s)-g.p(b,s))/abs(g.p(t[0],s)-g.p(t[1],s)),1);
            });
        });
        if (!cyclic) continue;
        for (int c:pts) if (c>b) {
            Term abc{a,b,c};
            if (!every([&](int s){return !close(angle(abc,s).real(),1) ||
                                              !close(angle(abc,s).imag());})) continue;
            auto o=center(g,abc,0);
            double r=abs(o-g.p(a));
            circles.insert(key(o/(1.+abs(o)))+.31*log(r),abc,[&](Term t){
                return every([&](int s){
                    auto u=center(g,abc,s),v=center(g,t,s);
                    return close(abs(u-v)/(1+abs(u))) && close(abs(u-g.p(a,s)),abs(v-g.p(t[0],s)));
                });
            });
        }
    }
    for (auto& group:circles.matches) {
        set<int> ids;
        for (auto t:group) ids.insert(t.begin(),t.end());
        Group circle{Cyclic,{}};
        for (int i:ids) circle.terms.push_back({i});
        out.push_back(move(circle));
    }
    circles=Index(0); // Release the circle index before allocating the angle index.
    for (auto& group:dirs.matches) {
        Group lines{Direction,{}};
        vector<Ids> perp;
        // In a parallel family a point belongs to exactly one line.
        // Pairs arrive lexicographically, so the least point of each
        // line introduces all its edges before the remaining pairs.
        vector<Ids> members;
        array<unordered_map<int,int>,2> membership;
        Point ref=direction(g,group.front(),0);
        for (auto [a,b,_]:group) {
            bool second=dot(ref,direction(g,{a,b},0))<0;
            auto& owner=membership[second];
            if (!owner.contains(a)) {
                owner[a]=members.size();
                members.push_back({a});
                (second?perp:lines.terms).push_back({a,b});
            }
            if (!owner.contains(b)) {
                owner[b]=owner.at(a);
                members[owner.at(a)].push_back(b);
            }
        }
        for (auto& line:members) if (line.size()>2) {
            Group col{Collinear,{}};
            for (int i:line) col.terms.push_back({i});
            out.push_back(move(col));
        }
        lines.split=lines.terms.size();
        lines.terms.insert(lines.terms.end(),perp.begin(),perp.end());
        if (lines.terms.size()>1) out.push_back(move(lines));
    }
    for (auto& group:lengths.matches) {
        Group equal{Length,{}};
        for (auto t:group) equal.terms.push_back({t[0],t[1]});
        out.push_back(move(equal));
    }
    if (!needAngles) return out;
    Index angles(3*triples);
    for (int b:pts) for (int a:pts) if (a!=b) for (int c:pts) if (c>a && c!=b) {
        Term abc{a,b,c};
        Point z=angle(abc,0);
        if (close(abs(z-1.))) continue;
        if (z.imag()<0 && !close(z.imag())) { swap(abc[0],abc[2]); z=conj(z); }
        // The folded directions lie on the upper semicircle. This
        // monotone key avoids the crowded extrema of a linear projection.
        angles.insert(z.real()/(1+abs(z.imag())),abc,[&](Term t){
            return every([&](int s){return close(abs(angle(abc,s)-angle(t,s)));});
        });
    }
    for (auto& group:angles.matches) {
        Group equal{Angle,{}};
        equal.right=every([&](int s){return close(abs(angle(group[0],s)+1.));});
        for (auto t:group) equal.terms.emplace_back(t.begin(),t.end());
        out.push_back(move(equal));
    }
    return out;
}
} // namespace geo
