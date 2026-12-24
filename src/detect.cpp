#include "detect.hpp"
#include <unordered_map>

namespace geo {
Ids Group::points() const {
    set<int> ids;
    for (auto& term:terms) ids.insert(term.begin(),term.end());
    return {ids.begin(),ids.end()};
}

// Squared unit directions represent unoriented lines modulo pi.
static Point dir(Point d) { return d*d/norm(d); }
static Point phase(Point a,Point b,Point c) { return dir(c-b)*conj(dir(a-b)); }

bool trueGoal(const Scene& g,const Goal& goal) {
    auto& [kind,a]=goal;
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
    int next, group=-1;
};
// Store only representatives in the hash chains. Probe adjacent cells so
// rounding at a cell boundary cannot split an otherwise identical key.
struct Index {
    unordered_map<long long,int> head;
    vector<Entry> entries;
    vector<vector<Term>> matches;

    template<class Equal>
    void insert(double key,Term t,Equal equal) {
        auto cell=llround(key*1e7);
        for (auto k=cell-1;k<=cell+1;k++) {
            auto it=head.find(k);
            if (it==head.end()) continue;
            for (int i=it->second;i>=0;i=entries[i].next) {
                auto& e=entries[i];
                if (!equal(e.t)) continue;
                if (e.group<0) {
                    e.group=matches.size();
                    matches.push_back({e.t});
                }
                matches[e.group].push_back(t);
                return;
            }
        }
        int& h=head.try_emplace(cell,-1).first->second;
        entries.push_back({t,h});
        h=int(entries.size())-1;
    }
};
double key(Point z) { return z.real()+.417*z.imag(); }
Point direction(const Scene& g,Term t,int s) {
    return dir(g.p(t[0],s)-g.p(t[1],s));
}
Point angle(const Scene& g,Term t,int s) {
    return phase(g.p(t[0],s),g.p(t[1],s),g.p(t[2],s));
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
    Index lengths,dirs,circles,angles;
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
        if (!g.opt.proof && g.opt.disabledCoincidences.contains("cyclic")) continue;
        for (int c:pts) if (c>b) {
            Term abc{a,b,c};
            if (!every([&](int s){return !close(angle(g,abc,s).real(),1) ||
                                              !close(angle(g,abc,s).imag());})) continue;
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
    if (!g.opt.proof && g.opt.disabledCoincidences.contains("angle")) return out;
    for (int b:pts) for (int a:pts) if (a!=b) for (int c:pts) if (c>a && c!=b) {
        Term abc{a,b,c};
        Point z=angle(g,abc,0);
        if (close(abs(z-1.))) continue;
        if (z.imag()<0 && !close(z.imag())) { swap(abc[0],abc[2]); z=conj(z); }
        angles.insert(key(z),abc,[&](Term t){
            return every([&](int s){return close(abs(angle(g,abc,s)-angle(g,t,s)));});
        });
    }
    for (auto& group:angles.matches) {
        Group equal{Angle,{}};
        equal.right=every([&](int s){return close(abs(angle(g,group[0],s)+1.));});
        for (auto t:group) equal.terms.emplace_back(t.begin(),t.end());
        out.push_back(move(equal));
    }
    return out;
}
} // namespace geo
