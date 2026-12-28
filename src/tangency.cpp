#include "detect.hpp"
#include <iterator>
#include <limits>

namespace geo {
// Use the smaller radius as the resolving scale. In particular a large,
// nearly straight circle must not make two close parallel curves tangent.
bool touches(const Shape& a,const Shape& b,bool line) {
    if (!(b.r>0)) return false;
    if (line) return abs(abs(cross(b.p-a.p,a.d))-b.r)<=eps*b.r;
    if (!(a.r>0)) return false;
    double small=min(a.r,b.r),large=max(a.r,b.r);
    double r2=norm(a.p-b.p),gap=r2-a.r*a.r-b.r*b.r;
    // Conservative squared-distance prefilter. Allow for subtraction
    // near an internal contact and verify survivors in length units.
    if (abs(abs(gap)-2*a.r*b.r)>8*eps*a.r*b.r+
        16*numeric_limits<double>::epsilon()*(r2+large*large)) return false;
    double d=abs(a.p-b.p),tol=eps*small;
    return d>eps*max(a.r,b.r) && abs(abs(d-max(a.r,b.r))-min(a.r,b.r))<=tol;
}

namespace {
// A descriptor lives only during discovery. Only survivors acquire scene
// IDs, dependencies, proof facts and names in the cross-trial catalog.
struct Curve {
    int id,a=-1,b=-1,c=-1;
    bool line(const Scene& g) const { return id<0?c<0:g.obj[id].type=='L'; }
    Shape get(const Scene& g,int s=0) const {
        if (id>=0) return g.obj[id].value[s];
        if (c<0) return evaluate("line",{g.p(a,s)},{g.p(b,s)},{});
        return evaluate("circumcircle",{g.p(a,s)},{g.p(b,s)},{g.p(c,s)});
    }
    int materialize(Scene& g) const {
        if (id>=0) return id;
        return c<0?g.add("line",{a,b}):g.add("circumcircle",{a,b,c});
    }
};

// Flat chains keyed by a continuous projection of the doubled direction.
// No angular seam. Cell collisions cost comparisons, never certificates.
class Directions {
    struct Entry { ptrdiff_t next; Point d; Curve curve; };
    vector<ptrdiff_t> heads,used;
    vector<Entry> entries;
    ptrdiff_t cell(Point d) const {
        return clamp<ptrdiff_t>((.5+.4*d.real()+.25*d.imag())*heads.size(),0,ssize(heads)-1);
    }
public:
    explicit Directions(size_t n):heads(max<size_t>(32,n),-1) { entries.reserve(n); }
    void clear() {
        for (auto i:used) heads[i]=-1;
        used.clear();
        entries.clear();
    }
    void put(Point d,Curve curve) {
        auto k=cell(d);
        if (heads[k]<0) used.push_back(k);
        entries.push_back({heads[k],d,curve});
        heads[k]=ssize(entries)-1;
    }
    template<class F> void lookup(Point d,double window,F visit) const {
        auto k=cell(d),span=1+ptrdiff_t(min(window,2.)*heads.size()*.5);
        for (auto j=max<ptrdiff_t>(0,k-span);j<min(ssize(heads),k+span+1);j++)
            for (auto i=heads[j];i>=0;i=entries[i].next)
                if (norm(entries[i].d-d)<=window*window) visit(entries[i].curve);
    }
    // If the inverted line has unit normal N, |V.N|=rho. Thus its
    // direction relative to V has |sin(theta)|=rho/|V|. The extrema of
    // asin on the uncertainty interval occur at its endpoints. Use the
    // square-root bound near a double root and scan when V is unresolved.
    template<class F> void tangents(Point v,double rho,double error,F visit) const {
        double r=abs(v);
        if (r+error<rho) return;
        if (!(r>8*error) || !isfinite(r+error)) {
            for (auto& e:entries) visit(e.curve);
            return;
        }
        double s=min(1.,rho/r),c=sqrt(max(0.,(1-s)*(1+s))),delta=error/r;
        double dc=min(sqrt(2*delta),2*delta/max(c,1e-15));
        double window=2*(delta+dc)+1e-10;
        Point z=squaredDirection(v),turn(1-2*s*s,2*c*s);
        lookup(z*turn,window,visit);
        if (c>0) lookup(z*conj(turn),window,visit);
    }
};

struct Target { Curve curve; Shape shape; bool line; };

// Sample extra targets without creating objects or advancing the generator.
// Reject repeated triples, alternate descriptions and unstable circles.
// Bound attempts even if every point lies on one line or circle.
static void sampleCircles(const Scene& g,const Ids& pts,vector<Target>& targets) {
    int n=pts.size(),remaining=g.opt.mixedCircles;
    if (n<3 || !remaining) return;
    auto rng=g.rng;
    set<array<int,3>> seen;
    auto include=[&](array<int,3> ids) {
        ranges::sort(ids);
        if (!seen.insert(ids).second) return;
        Curve c{-1,ids[0],ids[1],ids[2]};
        try {
            auto w=c.get(g);
            for (auto& t:targets) if (!t.line && close(t.shape.r,w.r) && close(abs(t.shape.p-w.p))) {
                bool same=true;
                for (int s=1;s<samples && same;s++) {
                    auto a=c.get(g,s),b=t.curve.get(g,s);
                    same=close(a.r,b.r) && close(abs(a.p-b.p));
                }
                if (same) return;
            }
            for (int s=0;s<samples;s++) {
                auto a=s?c.get(g,s):w;
                if (!(abs(a.p)<1e4 && a.r>=1e-6 && a.r<1e4)) return;
            }
            targets.push_back({c,w,false});
            --remaining;
        } catch (Invalid&) {}
    };
    if (double(n)*(n-1)*(n-2)/6<=remaining) {
        for (int i=0;i<n;i++) for (int j=i+1;j<n;j++) for (int k=j+1;k<n;k++)
            include({pts[i],pts[j],pts[k]});
        return;
    }
    for (long long tries=8LL*remaining;remaining && tries>0;--tries) {
        int i=rng()%n,j=rng()%(n-1),k=rng()%(n-2);
        if (j>=i) ++j;
        if (k>=min(i,j)) ++k;
        if (k>=max(i,j)) ++k;
        include({pts[i],pts[j],pts[k]});
    }
}
} // namespace

vector<Group> findTangencies(Scene& g,const vector<Group>& incidence,int added) {
    const bool lines=!g.opt.disabledCoincidences.contains("tangent_line");
    const bool circles=!g.opt.disabledCoincidences.contains("tangent_circle");
    if (!lines && !circles) return {};
    auto pts=g.ofType('P');
    const int n=pts.size(),base=g.obj.size();
    bool deep=g.opt.tangencies=="deep";
    bool incremental=added>=0 && !deep;
    if (incremental) {
        auto it=ranges::find(pts,added);
        if (it==pts.end()) throw runtime_error("expected a new point");
        iter_swap(pts.begin(),it);
    }
    vector<Target> targets;
    set<pair<int,int>> pairs;
    vector<Group> result;
    auto test=[&](Curve u,Curve v) {
        auto changed=[&](Curve c){return c.a==added || c.b==added || c.c==added;};
        if (incremental && !changed(u) && !changed(v)) return;
        if (v.line(g)) swap(u,v);
        bool line=u.line(g);
        if (!(line?lines:circles) || v.line(g)) return;
        try {
            for (int s=0;s<samples;s++)
                if (!touches(u.get(g,s),v.get(g,s),line)) return;
            int a=u.materialize(g),b=v.materialize(g);
            if (!line && b<a) swap(a,b);
            if (a!=b && pairs.emplace(a,b).second)
                result.push_back({line?TangentLine:TangentCircle,{{a},{b}}});
        } catch (Invalid&) {
            // Same domain as constructing the implicit objects explicitly.
        }
    };
    for (int i=0;i<base;i++) if (g.obj[i].type!='P') {
        if (!incremental) for (const auto& t:targets) test(t.curve,{i});
        targets.push_back({{i},g.obj[i].value[0],g.obj[i].type=='L'});
    }
    if (g.opt.tangencies=="explicit") return result;

    // Reuse one doubled direction per arm across all inversion centers.
    vector<Point> arms(pairSlots(pts.size()));
    auto slot=[&](int a,int b){return a*pts.size()+b;};
    auto D=[&](int a,int b)->Point& { return arms[slot(a,b)]; };
    for (int i=0;i<n;i++) for (int j=0;j<i;j++) {
        Point v=g.p(pts[i])-g.p(pts[j]);
        D(i,j)=D(j,i)=norm(v)>0?squaredDirection(v):Point{};
    }
    auto signature=[&](int p,int q,int r){return D(p,q)*D(p,r)*conj(D(q,r));};

    // At a known contact P, the tangent to (PQR) has the same direction
    // as Q'R' after inversion. Skip aliases within each incidence class.
    vector<int> local(base);
    for (int i=0;i<n;i++) local[pts[i]]=i;
    vector<vector<const Group*>> through(n);
    for (auto& h:incidence) if (h.kind==Collinear || h.kind==Cyclic)
        for (auto& t:h.terms) through[local[t[0]]].push_back(&h);
    Directions contact(arms.size());
    vector<bool> skip(arms.size());
    for (int p=0;p<n;p++) {
        contact.clear();
        fill(skip.begin(),skip.end(),false);
        for (auto h:through[p]) {
            int count=0;
            for (auto& x:h->terms) if (local[x[0]]!=p) {
                int q=local[x[0]];
                if (h->kind==Collinear && count) skip[slot(q,q)]=true;
                for (auto& y:h->terms) {
                    int r=local[y[0]];
                    if (r!=p && r<q && (h->kind==Collinear || count>=2)) skip[slot(r,q)]=true;
                }
                count++;
            }
        }
        if (lines) for (int q=0;q<n;q++) if (q!=p && !skip[slot(q,q)])
            contact.put(D(p,q),{-1,pts[p],pts[q]});
        for (int q=0;q<n;q++) if (q!=p) for (int r=q+1;r<n;r++) if (r!=p && !skip[slot(q,r)]) {
            Point d=signature(p,q,r);
            Curve t{-1,pts[p],pts[q],pts[r]};
            contact.lookup(d,8*eps,[&](Curve u){test(u,t);});
            if (circles && (!incremental || !p || !q)) contact.put(d,t);
        }
    }

    if (!deep && !incremental) sampleCircles(g,pts,targets);

    // All lines against explicit and sampled circles. In deep mode these lines are
    // also targets for the inverted circumcircle search below.
    Directions index(n);
    int pivots=incremental?1:n;
    if (lines) for (int p=0;p<pivots;p++) {
        index.clear();
        for (int q=p+1;q<n;q++) index.put(D(p,q),{-1,pts[p],pts[q]});
        for (auto& t:targets) if (!t.line)
            index.tangents(t.shape.p-g.p(pts[p]),t.shape.r,2*eps*t.shape.r,
                           [&](Curve l){test(l,t.curve);});
    }
    // Invert about P. For implicit center K relative to P and radius R,
    // Q'R' has unit normal K/R and offset 1/(2R). Its signed distance
    // condition is |(g+f Q').N|=rho, including f=0 (target through P).
    // No division by the target's power. For short rows a direct scan
    // is cheaper than building/querying the inverted index.
    vector<pair<Curve,Shape>> row;
    row.reserve(n);
    auto scanRow=[&](int p,int q) {
        Point origin=g.p(pts[p]),u=g.p(pts[q])-origin;
        double len=abs(u);
        bool direct=n-q-1<12 || targets.size()<4 || len<1e-7;
        row.clear();
        index.clear();
        bool populated=false;
        for (int r=q+1;r<n;r++) {
            Curve c{-1,pts[p],pts[q],pts[r]};
            Shape w;
            try { w=c.get(g); } catch (Invalid&) { continue; }
            if (w.r>=1e4 || w.r<1e-6) continue;
            populated=true;
            if (direct) row.push_back({c,w});
            else index.put(signature(p,q,r),c);
        }
        if (!populated) return;
        for (auto& t:targets) {
            if (!(t.line?lines:circles)) continue;
            auto& a=t.shape;
            if (direct) {
                for (auto& [c,w]:row) if (touches(a,w,t.line)) test(t.curve,c);
                continue;
            }
            Point delta=origin-a.p,normal=t.line?Point(-a.d.imag(),a.d.real()):delta;
            double f=t.line?2*dot(normal,delta):norm(delta)-a.r*a.r;
            Point v=normal+f*(u/norm(u));
            // The line residual is divided by R and bounded by eps.
            // Circle residual is the squared center-distance residual
            // divided by 2R. Since tol=eps*min(r,R), it is <=3*eps*r.
            // Account also for cancellation in power and the inversion.
            double rho=t.line?1:a.r;
            double roundoff=64*numeric_limits<double>::epsilon()*
                (abs(normal)+(t.line?2*abs(delta):norm(delta)+a.r*a.r)/len);
            index.tangents(v,rho,roundoff+eps*(t.line?1:3*rho),
                           [&](Curve c){test(t.curve,c);});
        }
    };
    // Stream implicit targets in quadratic batches instead of retaining
    // all O(n^3) circumcircles. Keep verified pairs across all batches.
    auto scanBatch=[&] {
        if (targets.empty()) return;
        for (int p=0;p<pivots;p++) for (int q=p+1;q+1<n;q++) scanRow(p,q);
        targets.clear();
    };
    if (deep) {
        auto include=[&](Curve c) {
            try { targets.push_back({c,c.get(g),c.line(g)}); }
            catch (Invalid&) { return; }
            if (targets.size()>=arms.size()) scanBatch();
        };
        for (int p=0;p<n;p++) for (int q=p+1;q<n;q++) {
            if (lines) include({-1,pts[p],pts[q]});
            if (circles) for (int r=q+1;r<n;r++) include({-1,pts[p],pts[q],pts[r]});
        }
    }
    scanBatch();
    // Complete the twins of newly materialized objects without changing
    // the generation pool or the independent parameter slots.
    for (int i=base,end=g.obj.size();i<end;i++) {
        Ids a=g.obj[i].args;
        for (int& j:a) j=g.obj[j].twin;
        if (ranges::find(a,-1)!=a.end()) continue;
        try {
            int j=g.add(g.obj[i].op,a);
            g.obj[i].twin=j;
            g.obj[j].twin=i;
        } catch (Invalid&) {}
    }
    return result;
}
} // namespace geo
