// Compare the mixed detector with an independent all-pairs scan. The
// random points have no prescribed incidences. Only the explicit targets
// are planted. Each target has a stable ID and each point triple is unique.
#include "../src/detect.hpp"
#include <cassert>
#include <chrono>

using namespace geo;
using Clock=chrono::steady_clock;
using Keys=set<pair<int,Ids>>;

static Shape through(Point x,Point y,Point z) {
    auto u=y-x,v=z-x;
    double a=u.real(),b=u.imag(),c=v.real(),d=v.imag();
    double det=2*(a*d-b*c);
    if (abs(det)<2e-6*abs(u)*abs(v)) return {};
    Point o((d*norm(u)-b*norm(v))/det,(a*norm(v)-c*norm(u))/det);
    return {x+o,{},abs(o)};
}

static bool reference(Shape a,Shape b,bool line) {
    long double x=b.p.real()-a.p.real(),y=b.p.imag()-a.p.imag();
    if (line) return abs(abs(x*a.d.imag()-y*a.d.real())-b.r)<=1e-8L*b.r;
    long double d=hypotl(x,y);
    return d>1e-8L*max(a.r,b.r) &&
        min(abs(d-a.r-b.r),abs(d-abs(a.r-b.r)))<=1e-8L*min(a.r,b.r);
}

static void compare(int n,int m,int seed,bool bench) {
    Scene g({},seed);
    auto start=Clock::now();
    auto draw=[&]{return generate_canonical<double,53>(g.rng);};
    for (int i=0;i<n+2*m;i++)
        g.obj.push_back({to_string(i),"sample",{},i<n?'P':i<n+m?'L':'C',0});
    for (int s=0;s<samples;s++) {
        double scale=pow(10.,(seed%5)-2);
        for (int i=0;i<n;i++) {
            double t=draw()*6.28;
            g.obj[i].value[s]={polar(scale*(i<3?1.:.3+draw()),i<3?2.*i:t)};
        }
        for (int j=0;j<m;j++) {
            Point u=polar(1.,6.28*draw());
            double r=scale*(.2+.5*draw());
            g.obj[n+j].value[s]={scale*u,Point(-u.imag(),u.real())};
            g.obj[n+m+j].value[s]={(scale+(j%2?r:-r))*u,{},r};
        }
    }
    auto input=g;
    auto groups=findTangencies(g,{});
    auto end=Clock::now();
    Keys fast,slow;
    for (auto& h:groups) {
        int i=h.terms[0][0],j=h.terms[1][0];
        if (i>=n+2*m) swap(i,j);
        auto key=g.obj[j].args;
        if (key.empty()) key={j};
        ranges::sort(key);
        fast.emplace(i,key);
    }
    // The reference evaluates its own circumcenters on demand and
    // visits every target, without an angular or squared-distance filter.
    auto scan=[&](int i,int j,int k) {
        auto shape=[&](int s) {
            Point p=g.p(i,s),q=g.p(j,s);
            if (k<0) return Shape{p,(q-p)/abs(q-p)};
            return through(p,q,g.p(k,s));
        };
        Shape a=shape(0);
        if (k>=0 && (!(a.r>=1e-6 && a.r<1e4) || abs(a.p)>=1e4)) return;
        for (int b=n+(k<0?m:0);b<n+2*m;b++) {
            bool ok=true;
            for (int s=0;s<samples;s++) {
                auto x=s?shape(s):a,y=g.obj[b].value[s];
                if (!(k<0?reference(x,y,true):x.r>=1e-6 && x.r<1e4 && abs(x.p)<1e4 &&
                    reference(y,x,b<n+m))) { ok=false; break; }
            }
            if (ok) slow.emplace(b,k<0?Ids{i,j}:Ids{i,j,k});
        }
    };
    for (int i=0;i<n;i++) for (int j=i+1;j<n;j++) {
        scan(i,j,-1);
        for (int k=j+1;k<n;k++) scan(i,j,k);
    }
    for (int i=n;i<n+2*m;i++) for (int j=max(n+m,i+1);j<n+2*m;j++) {
        bool ok=true;
        for (int s=0;s<samples;s++)
            if (!reference(g.obj[i].value[s],g.obj[j].value[s],i<n+m)) ok=false;
        if (ok) slow.emplace(i,Ids{j});
    }
    if (fast!=slow || int(fast.size())<2*m) {
        cerr<<"Mismatch at seed "<<seed<<": "<<fast.size()<<" vs "<<slow.size()<<'\n';
        exit(1);
    }
    auto done=Clock::now();
    if (bench) {
        auto ms=[](auto t){return chrono::duration<double,milli>(t).count();};
        cout<<n<<" points: "<<ms(end-start)<<" ms mixed incl. setup, "
            <<ms(done-end)<<" ms reference, "<<fast.size()<<" matches\n";
    }
    auto added=findTangencies(input,{},0);
    assert(int(added.size())==2*m);
}

// Neither circle nor their common tangent has an explicit ID.
static int implicit(bool known,int extra=0,int budget=-1,int seed=1) {
    Scene g({},seed);
    g.opt.tangencies=budget<0?"deep":"mixed";
    if (budget>=0) g.opt.mixedCircles=budget;
    vector<Point> p;
    // Put the defining points last so this also tests later batches.
    auto draw=[&]{return 5+generate_canonical<double,53>(g.rng);};
    for (int i=0;i<extra;i++) p.push_back({draw(),draw()});
    p.insert(p.end(),{{0,1},{0,-1},{-1,0},{2,1},{2,-1},{3,0},{1,3},{1,4}});
    if (known) p.push_back({1,0});
    for (int i=0;i<int(p.size());i++) {
        Object o{to_string(i),"given",{},'P',0};
        o.value.fill({p[i]});
        g.obj.push_back(o);
    }
    int lines=0,circles=0;
    auto rng=g.rng;
    for (auto& h:findTangencies(g,{})) {
        auto a=g.obj[h.terms[0][0]].value[0],b=g.obj[h.terms[1][0]].value[0];
        auto target=[](Shape w){return close(w.r,1) && (close(abs(w.p)) || close(abs(w.p-Point(2,0))));};
        if (!target(b)) continue;
        if (h.kind==TangentLine && close(a.p.real(),1) && close(a.d.real())) lines++;
        if (h.kind==TangentCircle && target(a)) circles++;
    }
    assert(g.rng==rng);
    assert(circles==(lines>0));
    return lines;
}

int main(int argc,char**) {
    assert(implicit(false)==2);
    assert(implicit(false,25)==2); // Later batches, omitted contact
    assert(implicit(true,0,0)==2);
    assert(implicit(false,0,0)==0);
    assert(implicit(false,0,64)==2); // All 56 triples fit
    int hits=0;
    for (int seed=1;seed<=128;seed++) {
        int count=implicit(false,0,1,seed);
        assert(count<=1 && count==implicit(false,0,1,seed));
        hits+=count;
    }
    assert(hits>0 && hits<128);
    Shape c{{0,0},{},1};
    assert(!touches(c,c,false));
    assert(!touches(c,{{0,0},{},2},false));
    assert(!touches(c,{{2.000001,0},{},1},false));
    assert(!touches({{0,1.000001},{1,0}},c,true));
    assert(touches({{0,1},{-1,0}},c,true));
    for (int i=0;i<20;i++) compare(14+i,43,i,false);
    cout<<"20 drawings, 1720 planted mixed contacts matched\n";
    if (argc>1) for (int n:{14,28,50,80,100,120}) compare(n,n,42,true);
}
