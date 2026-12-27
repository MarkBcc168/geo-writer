#include "scene.hpp"
#include <functional>

namespace geo {
namespace {
// A partial assignment needs only the ancestors of curve and exchange
// constraints. Defer a check if any required input is still unassigned.
struct Replay {
    const Scene& g;
    const Ids& image;
    Ids state;
    vector<Shape> values;
    int sample=0;
    Replay(const Scene& g,const Ids& image):g(g),image(image),state(g.initial),values(g.initial) {}
    bool ready(int i) {
        if (state[i]) return state[i]>0;
        state[i]=-1;
        if (g.independent(i)) {
            if (image[i]<0) return false;
            values[i]=g.obj[image[i]].value[sample];
        } else {
            auto& o=g.obj[i];
            Shape a[3]{};
            int n=0;
            for (int j:o.args) {
                if (!ready(j)) return false;
                a[n++]=values[j];
            }
            values[i]=evaluate(o.op,a[0],a[1],a[2]);
        }
        state[i]=1;
        return true;
    }
    bool check(const Ids& variables,int s) {
        sample=s;
        ranges::fill(state,0);
        try {
            for (int i:variables) {
                int j=image[i];
                if (j<0) continue;
                Point x=g.p(j,s);
                if (!g.obj[i].args.empty()) {
                    int k=g.obj[i].args.front();
                    if (ready(k)) {
                        auto v=values[k];
                        if (g.obj[k].type=='L' ? !close(cross(x-v.p,v.d)) : !close(abs(x-v.p),v.r))
                            return false;
                    }
                }
                if (!g.independent(j) && ready(j) && !close(abs(values[j].p-g.p(i,s)))) return false;
            }
            if (g.start=="cyclic_quadrilateral" || g.start=="triangle_side") {
                for (int i=0;i<4;i++) if (!ready(i)) return true;
                if (g.start=="triangle_side") {
                    auto l=evaluate("line",values[1],values[2],{});
                    return close(cross(values[3].p-l.p,l.d));
                }
                auto k=evaluate("circumcircle",values[0],values[1],values[2]);
                return close(abs(values[3].p-k.p),k.r);
            }
            return true;
        } catch (Invalid&) { return false; }
    }
};

Ids parameters(const Scene& g) {
    Ids result;
    for (int i=0;i<g.initial;i++) if (g.independent(i)) result.push_back(i);
    return result;
}
}

void Scene::applySymmetry() {
    auto t=tokens(opt.swap);
    size_t pos=0;
    auto take=[&]() {
        if (pos>=t.size()) throw runtime_error("incomplete symmetry pair");
        return t[pos++];
    };
    auto expect=[&](string s){ if (take()!=s) throw runtime_error("expected "+s+" in symmetry"); };
    Ids image(initial,-1);
    auto point=[&]() {
        string name=take();
        if (!names.contains(name) || obj[names.at(name)].type!='P')
            throw runtime_error("unknown symmetry point "+name);
        return names.at(name);
    };
    while (pos<t.size()) {
        if (pos) expect(",");
        bool bracket=pos<t.size() && t[pos]=="(";
        if (bracket) take();
        int i=point();
        expect(",");
        int j=point();
        if (bracket) expect(")");
        if (i==j || image[i]>=0 || image[j]>=0 || (!independent(i) && !independent(j)))
            throw runtime_error("use disjoint pairs with at least one independent point per pair");
        image[i]=j;
        image[j]=i;
    }
    auto vars=parameters(*this);
    for (int i:vars) if (image[i]<0) image[i]=i;
    Replay replay(*this,image);
    for (int s=0;s<samples;s++) if (!replay.check(vars,s))
        throw runtime_error("symmetry violates a constraint or is not an involution");
    for (int i=0;i<initial;i++) obj[i].twin=image[i];
    try { for (int i=roots;i<initial;i++) mirror(i); }
    catch (Invalid&) { throw runtime_error("invalid reflected input"); }
}

string Scene::symmetries() const {
    auto vars=parameters(*this);
    if (vars.size()>9) return "#truncated: more than nine independent points\n";
    Ids image(initial,-1),targets;
    for (int i=0;i<initial;i++)
        if (!independent(i) && obj[i].type=='P' && names.contains(obj[i].name))
            targets.push_back(i);

    // Search by increasing number of constructed partners. In particular,
    // finish simple permutations before a large catalog can exhaust the budget.
    // Each displaced variable must be recoverable from at least one
    // selected construction. Otherwise the map loses that coordinate.
    vector<int> bit(initial),support(initial);
    for (size_t k=0;k<vars.size();k++) bit[vars[k]]=1<<k;
    for (int i=0;i<initial;i++) {
        support[i]=bit[i];
        for (int j:obj[i].args) support[i]|=support[j];
    }
    // Assign variables determining a fixed slider's support early, so
    // its incidence can cut off the search before unrelated choices.
    Ids priority(vars.size());
    for (size_t k=0;k<vars.size();k++)
        for (int i:vars) if (!obj[i].args.empty() && (support[obj[i].args[0]] & bit[vars[k]]))
            priority[k]++;
    Replay replay(*this,image);
    int visited=0,found=0;
    bool truncated=false;
    ostringstream out;
    // Select which independent variables need constructed partners first.
    // This fixes all other coordinates before branching over the large
    // target list, so inverse checks can often reject a partner immediately.
    auto budget=[&]() {
        if (++visited>50000 || found>=256) truncated=true;
        return !truncated;
    };
    auto partners=[&](auto&& self,int displaced,int left,int covered)->void {
        if (!budget()) return;
        if (!left) {
            for (int s=1;s<samples;s++) if (!replay.check(vars,s)) return;
            bool any=false;
            for (int i:vars) if (image[i]>i || !independent(image[i])) {
                if (any) out<<',';
                out<<obj[i].name<<','<<obj[image[i]].name;
                any=true;
            }
            if (any) { out<<'\n'; found++; }
            return;
        }
        // Prefer sliders on curves that can already be evaluated.
        int first=-1,best=-1;
        for (size_t k=0;k<vars.size();k++) {
            int i=vars[k];
            if (!(left & bit[i])) continue;
            if (priority[k]>best) { first=i; best=priority[k]; }
            if (!obj[i].args.empty() && !(support[obj[i].args.front()] & left)) {
                first=i;
                break;
            }
        }
        int rest=left^bit[first];
        for (int j:targets) {
            if (truncated) break;
            if (image[j]>=0 || !(support[j]&displaced)) continue;
            int available=covered|support[j];
            if (!rest && (displaced & ~available)) continue;
            if (!budget()) break;
            image[first]=j;
            image[j]=first;
            if (replay.check(vars,0)) self(self,displaced,rest,available);
            image[first]=image[j]=-1;
        }
    };
    auto search=[&](auto&& self,int remaining,int displaced)->void {
        if (!budget()) return;
        int first=-1,left=0;
        for (int i:vars) if (image[i]<0 && !(displaced&bit[i])) {
            if (first<0) first=i;
            left++;
        }
        if (left<remaining || !replay.check(vars,0)) return;
        if (!left) {
            partners(partners,displaced,displaced,0);
            return;
        }
        auto assign=[&](int j) {
            image[first]=j;
            image[j]=first;
            self(self,remaining,displaced);
            image[first]=image[j]=-1;
        };
        if (left>remaining) assign(first);
        if (left>=remaining+2)
            for (int j:vars) if (!truncated && j>first && image[j]<0) assign(j);
        if (remaining) self(self,remaining-1,displaced|bit[first]);
    };
    for (int k=0;k<=int(min(vars.size(),targets.size())) && !truncated;k++) search(search,k,0);
    if (truncated) out<<"#truncated: number of symmetries limit reached\n";
    return out.str();
}
} // namespace geo
