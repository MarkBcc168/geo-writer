#include "prover.hpp"
#include <memory>

namespace geo {
namespace {
using Blocks=vector<Ids>;
bool symmetric(const Scene& g,const Group& group) {
    auto canonical=[&](bool mirror,bool reverse) {
        Blocks items=group.terms;
        for (auto& term:items) {
            if (mirror) for (int& i:term) i=g.obj[i].twin;
            if (term.size()==2 || (group.right && term.size()==3)) {
                if (term.front()>term.back()) swap(term.front(),term.back());
            } else if (reverse) swap(term.front(),term.back());
        }
        ranges::sort(items);
        return items;
    };
    auto original=canonical(false,false);
    return original==canonical(true,false) || (group.kind==Angle && original==canonical(true,true));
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

void report(const Scene& g,const Rules& rules) {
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
    set<int> used;
    vector<string> lines;
    // Reuse a prover for groups with identical construction ancestry.
    // A fresh local index also restores line representatives excluded
    // by the scope and avoids rescanning the full trial for every goal.
    map<Ids,vector<int>> batches;
    for (int i=0;i<int(groups.size());i++) {
        if (g.opt.symmetric && !symmetric(g,groups[i])) continue;
        batches[g.opt.local?g.closure(groups[i].points()):Ids{}].push_back(i);
    }
    for (auto& [scope,indices]:batches) {
        if (g.opt.local) selectScope(scope);
        for (int i:indices) {
            auto& group=groups[i];
            bool sym=symmetric(g,group);
            auto pts=group.points(),deps=g.closure(pts);
            auto blocks=proved(group,*prover);
            bool easy=blocks.size()==1 && blocks.front().size()==group.terms.size();
            if (easy && !g.opt.easy) continue;
            used.insert(deps.begin(),deps.end());
            Ids all(group.terms.size());
            iota(all.begin(),all.end(),0);
            string text=describe(g,group,all)+special(g,group);
            text+=sym?" [symmetric]":" [asymmetric]";
            text+=" "+g.format("unused",unused(g,pts,deps));
            if (easy) text+=" [proved]";
            else {
                text+="\n  proved:";
                bool any=false;
                for (auto& block:blocks) if (block.size()>1) {
                    text+=(any?" ; ":" ")+describe(g,group,block);
                    any=true;
                }
                if (!any) text+=" none";
            }
            lines.push_back(move(text));
        }
    }
    Ids base(g.roots);
    iota(base.begin(),base.end(),0);
    cout<<g.format(g.start,base)<<'\n';
    for (int i:used) if (i>=g.roots) cout<<g.definition(i)<<'\n';
    cout<<lines.size()<<" theorem groups\n";
    for (auto& line:lines) cout<<line<<'\n';
}
} // namespace geo
