#include "report.hpp"
#include <memory>

namespace geo {
namespace {
using Blocks=vector<Ids>;
// Normalize the interchangeable operands of each construction.
Ids operands(const string& op,Ids a) {
    if (op=="line" || op=="midpoint" || op=="perp_bisector" || op=="diameter" ||
        op=="intersect" || op=="circumcenter" || op=="orthocenter" || op=="incenter" ||
        op=="circumcircle" || op=="incircle") ranges::sort(a);
    else if (op=="excenter" && a[1]>a[2]) swap(a[1],a[2]);
    else if (op=="circle_circle" && a[0]>a[1]) swap(a[0],a[1]);
    else if ((op=="angle_bisector" || op=="external_bisector" || op=="parallelogram")
             && a[0]>a[2]) swap(a[0],a[2]);
    return a;
}

// Match groups independently of enumeration order, the choice of first
// perpendicular family and simultaneous reversal of directed angles.
Blocks signature(const Group& group) {
    auto terms=group.terms;
    for (auto& t:terms) if ((t.size()==2 || group.right) && t.front()>t.back())
        swap(t.front(),t.back());
    if (group.kind==Direction) {
        Blocks other(terms.begin()+group.split,terms.end());
        terms.resize(group.split);
        ranges::sort(terms);
        ranges::sort(other);
        if (other<terms) swap(terms,other);
        terms.push_back({});
        terms.insert(terms.end(),other.begin(),other.end());
    } else {
        ranges::sort(terms);
        if (group.kind==Angle && !group.right) {
            auto reversed=terms;
            for (auto& t:reversed) swap(t.front(),t.back());
            ranges::sort(reversed);
            return min(terms,reversed);
        }
    }
    return terms;
}

// Opposite rays define the same arm modulo 180 degrees. Use the same
// representatives for display and symmetry checks, keeping all original
// terms available to the prover.
class LineIndex {
    map<pair<int,int>,int> arms;
    map<pair<int,int>,Ids> lines;

    void normalize(Group& group) const {
        if (group.kind==Angle) {
            set<Ids> unique;
            for (auto& t:group.terms) {
                for (int end:{0,2}) {
                    auto it=arms.find({t[1],t[end]});
                    if (it!=arms.end()) t[end]=it->second;
                }
                if (group.right && t[0]>t[2]) swap(t[0],t[2]);
                unique.insert(t);
            }
            group.terms.assign(unique.begin(),unique.end());
        } else if (group.kind==Direction) {
            // The detector already takes one pair per line. Choose the
            // same pair across trials even if the local ID order changes.
            for (auto& t:group.terms) {
                auto it=lines.find({t[0],t[1]});
                if (it!=lines.end()) t=it->second;
            }
        }
    }
public:
    LineIndex(const vector<Group>& groups,const Ids& global) {
        for (auto& group:groups) if (group.kind==Collinear) {
            auto points=group.points();
            ranges::sort(points,{},[&](int i){return global[i];});
            for (int v:points) for (int p:points) if (p!=v) {
                arms[{v,p}]=points[v==points.front()?1:0];
                lines[{v,p}]={points[0],points[1]};
            }
        }
    }
    bool prepare(Group& group,const Scene& g) const {
        normalize(group);
        Group mirror=group;
        for (auto& t:mirror.terms) for (int& i:t) {
            i=g.obj[i].twin;
            if (i<0) return false;
        }
        normalize(mirror);
        return signature(group)==signature(mirror);
    }
};

// Keep the complete candidate index for proof search. In particular, a
// suppressed collinearity may still be needed to prove a cyclic goal.
vector<Group> selectGroups(const vector<Group>& groups,const set<string>& disabled) {
    vector<Group> result;
    bool parallel=!disabled.contains("parallel");
    bool perpendicular=!disabled.contains("perpendicular");
    for (const auto& group:groups) {
        if (group.kind!=Direction) {
            const char* name=group.kind==Collinear?"collinear":group.kind==Cyclic?"cyclic":
                             group.kind==Length?"equal":"angle";
            if (!disabled.contains(name)) result.push_back(group);
        } else if (parallel && perpendicular) result.push_back(group);
        else {
            auto& t=group.terms;
            int n=t.size(),mid=group.split;
            if (parallel) {
                if (mid>1) result.push_back({Direction,{t.begin(),t.begin()+mid},mid});
                if (n-mid>1) result.push_back({Direction,{t.begin()+mid,t.end()},n-mid});
            } else if (perpendicular) {
                for (int i=0;i<mid;i++) for (int j=mid;j<n;j++)
                    result.push_back({Direction,{t[i],t[j]},1});
            }
        }
    }
    return result;
}

Ids unused(const Scene& g,const Ids& points,const Ids& deps) {
    Ids unused;
    for (int i=0;i<g.initial;i++) if (g.obj[i].type=='P') {
        if (!ranges::binary_search(deps,i)) { unused.push_back(i); continue; }
        if (ranges::binary_search(points,i) || i>=g.roots || g.start=="triangle_side" ||
            g.start=="cyclic_quadrilateral") continue;
        // A free vertex entering only via a center which can itself
        // move freely can be eliminated from the statement.
        Ids children;
        for (int j:deps) if (ranges::find(g.obj[j].args,i)!=g.obj[j].args.end()) children.push_back(j);
        if (children.size()==1) {
            auto& op=g.obj[children[0]].op;
            if (op=="incenter" || op=="excenter" || op=="orthocenter" ||
                op=="midpoint" || op=="parallelogram" || op=="reflect_point") unused.push_back(i);
        }
    }
    return unused;
}

string special(const Scene& g,const Group& group) {
    if (group.right) return " [90 degrees]";
    if (group.kind!=Cyclic || group.terms.size()!=4) return "";
    auto p=group.points();
    bool iso=false,right=false;
    do {
        iso|=trueGoal(g,{"parallel",p});
        right|=trueGoal(g,{"perpendicular",{p[0],p[1],p[1],p[2]}});
    } while (next_permutation(p.begin(),p.end()));
    return string(iso?" [isosceles trapezoid]":"")+(right?" [two right angles]":"");
}

string describe(const Scene& g,const Group& group,const Ids& subset) {
    if (group.kind==Collinear || group.kind==Cyclic) {
        Ids ids;
        for (int i:subset) ids.push_back(group.terms[i][0]);
        return g.format(group.kind==Cyclic?"cyclic":"collinear",ids);
    }
    string text;
    bool perpendicular=false;
    for (int i:subset) {
        bool second=i>=group.split;
        if (!text.empty()) {
            if (group.kind!=Direction) text+=" = ";
            else if (second!=perpendicular) text+=") perp (";
            else text+=" || ";
        }
        perpendicular=second;
        text+=g.format(group.kind==Angle?"angle":group.kind==Length?"length":"line",group.terms[i]);
    }
    return group.kind==Direction?"("+text+")":text;
}

// A maximal proved subline or subcircle is determined by a pair or
// triple of anchors. Include every other point proved incident with it.
Blocks proved(const Group& group,Prover& prover) {
    if (group.kind!=Collinear && group.kind!=Cyclic) return prover.partitions(group);
    int n=group.terms.size(),m=group.kind==Cyclic?3:2;
    Blocks result;
    for (int i=0;i<n;i++) for (int j=i+1;j<n;j++) for (int k=j+1;k<(m==3?n:j+2);k++) {
        Ids base{i,j};
        if (m==3) base.push_back(k);
        if (ranges::any_of(result,[&](auto& b){return ranges::includes(b,base);})) continue;
        Ids ids;
        for (int t:base) ids.push_back(group.terms[t][0]);
        Ids block=base;
        for (int t=0;t<n;t++) if (!ranges::binary_search(base,t)) {
            ids.push_back(group.terms[t][0]);
            if (prover.prove({m==3?"cyclic":"collinear",ids})) block.push_back(t);
            ids.pop_back();
        }
        if (int(block.size())>m) {
            ranges::sort(block);
            result.push_back(block);
            if (int(block.size())==n) return result;
        }
    }
    return result;
}
} // namespace

Ids Report::registerObjects(const Scene& g) {
    if (!catalog.roots) {
        catalog.start=g.start;
        catalog.roots=g.roots;
        catalog.names=g.names;
        catalog.obj.assign(g.obj.begin(),g.obj.begin()+g.initial);
    }
    Ids ids(g.obj.size());
    iota(ids.begin(),ids.end(),0);
    for (int i=g.initial;i<int(g.obj.size());i++) {
        Object o=g.obj[i];
        for (int& j:o.args) j=ids[j];
        auto key=pair{o.op,operands(o.op,o.args)};
        auto [it,fresh]=constructions.try_emplace(key,catalog.obj.size());
        ids[i]=it->second;
        if (fresh) {
            o.name="_"+to_string(ids[i]);
            while (catalog.names.contains(o.name)) o.name+="_";
            catalog.names[o.name]=ids[i];
            catalog.obj.push_back(move(o));
        }
    }
    return ids;
}

void Report::collect(const Scene& g,const Rules& rules) {
    if (!g.opt.proof && g.opt.disabledCoincidences.size()==6) {
        if (!catalog.roots) registerObjects(g);
        return;
    }
    auto groups=detect(g,g.ofType('P'));
    vector<Group> localGroups;
    unique_ptr<Prover> prover;
    auto selectScope=[&](const Ids& scope) {
        Ids points;
        for (int i:scope) if (g.obj[i].type=='P') points.push_back(i);
        localGroups=detect(g,points);
        prover=make_unique<Prover>(g,localGroups,rules,scope);
    };
    if (!g.opt.local) prover=make_unique<Prover>(g,groups,rules);
    if (g.opt.proof) {
        for (auto& goal:g.goals) {
            if (g.opt.local) selectScope(g.closure(goal.ids));
            cout<<g.format(goal.kind,goal.ids);
            if (int id=prover->prove(goal)) {
                cout<<" PROVED\n";
                prover->print(id);
            } else cout<<(trueGoal(g,goal)?" NOT PROVED\n":" NUMERICAL MISMATCH\n");
        }
        return;
    }
    auto global=registerObjects(g);
    auto display=selectGroups(groups,g.opt.disabledCoincidences);
    LineIndex index(groups,global);
    vector<bool> symmetry(display.size());
    // Reuse a prover for groups with identical construction ancestry.
    // A fresh local index also restores line representatives excluded
    // by the scope and avoids rescanning the full trial for every goal.
    map<Ids,vector<int>> batches;
    for (int i=0;i<int(display.size());i++) {
        symmetry[i]=index.prepare(display[i],g);
        if (display[i].terms.size()<2 || (g.opt.symmetric && !symmetry[i])) continue;
        batches[g.opt.local?g.closure(display[i].points()):Ids{}].push_back(i);
    }
    for (auto& [scope,indices]:batches) {
        if (g.opt.local) selectScope(scope);
        for (int i:indices) {
            auto& group=display[i];
            bool sym=symmetry[i];
            auto pts=group.points(),deps=g.closure(pts);
            auto blocks=proved(group,*prover);
            bool easy=blocks.size()==1 && blocks.front().size()==group.terms.size();
            if (easy && !g.opt.easy) continue;
            Group named=group;
            for (auto& term:named.terms) for (int& id:term) id=global[id];
            if (!seen.emplace(group.kind,signature(named)).second) continue;
            for (int id:deps) used.insert(global[id]);
            Ids all(group.terms.size());
            iota(all.begin(),all.end(),0);
            string marker=special(g,group);
            auto missing=unused(g,pts,deps);
            string text=describe(catalog,named,all)+marker;
            text+=sym?" [symmetric]":" [asymmetric]";
            text+=" "+g.format("unused",missing);
            if (easy) text+=" [proved]";
            else {
                bool any=false;
                for (auto& block:blocks) if (block.size()>1) {
                    text+=(any?" ; ":"\n  proved: ")+describe(catalog,named,block);
                    any=true;
                }
            }
            int priority=!missing.empty()?2:!marker.empty()?1:0;
            buckets[(sym?0:3)+priority].push_back(move(text));
        }
    }
}

void Report::print() const {
    const auto& g=catalog;
    Ids base(g.roots);
    iota(base.begin(),base.end(),0);
    cout<<g.format(g.start,base)<<'\n';
    for (int i:used) if (i>=g.roots) cout<<g.definition(i)<<'\n';
    size_t count=0;
    for (auto& bucket:buckets) count+=bucket.size();
    cout<<count<<" theorem groups\n";
    for (auto& bucket:buckets) for (auto& line:bucket) cout<<line<<'\n';
}
} // namespace geo
