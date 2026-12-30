#include "rewrite.hpp"

namespace geo {
// Enumerate anchors in increasing maximum depth. A better choice tightens
// the cutoff for the rest of the search. Never form a cubic candidate list.
bool chooseAnchors(Scene& g,int i,Ids points) {
    auto& curve=g.obj[i];
    bool circle=curve.type=='C';
    if (points.size()<(circle?4u:2u)) return false;
    ranges::sort(points,{},[&](int j){return pair{g.obj[j].depth,j};});
    bool changed=false;
    auto consider=[&](Ids a) {
        const string op=circle?"circumcircle":"line";
        if (op==curve.op && operands(op,a)==operands(op,curve.args)) return;
        try {
            for (int s=0;s<samples;s++) {
                auto v=evaluate(op,{g.p(a[0],s)},{g.p(a[1],s)},circle?Shape{g.p(a[2],s)}:Shape{});
                if (!valid(curve.type,v) || !same(curve.type,v,curve.value[s])) return;
            }
            changed |= improve(g,i,op,a);
        } catch (Invalid&) {}
    };
    for (int k=circle?2:1;k<int(points.size()) && g.obj[points[k]].depth<=curve.depth;k++)
        for (int j=circle?1:0;j<k;j++) {
            if (!circle) consider({points[j],points[k]});
            else for (int h=0;h<j;h++) consider({points[h],points[j],points[k]});
        }
    return changed;
}

// Run after sampling, so changing a description cannot bias future draws.
// Only points increase depth. Helper dependencies may have equal depth.
void Scene::rewriteDefinitions(const Rewrites& rules) {
    const int count=obj.size();
    // Preserve the input parametrization, including its curve definitions.
    const int fixed=general?initial:roots;
    auto points=ofType('P');
    bool changed=false;
    vector<pair<double,int>> lookup;
    for (int i:points) lookup.emplace_back(p(i).real(),i);
    ranges::sort(lookup);

    // The base has at most four points. Try all ordered triples without
    // duplicating the geometry formulas or retaining any new points.
    for (int a=0;a<roots;a++) for (int b=0;b<roots;b++) if (a!=b)
        for (int c=0;c<roots;c++) if (c!=a && c!=b) {
            for (auto op:{"circumcenter","orthocenter","incenter","excenter",
                          "arc_midpoint","opposite_arc_midpoint",
                          "parallelogram","trapezoid"}) {
                try {
                    int i=add(op,{a,b,c});
                    if (i==count) obj.pop_back();
                    else if (i>=fixed) improve(*this,i,op,{a,b,c});
                } catch (Invalid&) {}
            }
        }

    set<int> inputHelpers;
    // Complete a pair of right angles even if its circumcircle was never
    // sampled. Only add a helper when the diameter is actually present.
    for (int i:points) {
        if (i<fixed || obj[i].op!="intersect" || obj[i].depth<=1) continue;
        auto args=obj[i].args;
        if (obj[args[0]].op!="perpendicular_line" ||
            obj[args[1]].op!="perpendicular_line") continue;
        int b=obj[args[0]].args[0],c=obj[args[1]].args[0];
        if (b==c || b==i || c==i) continue;
        for (int a:points) {
            if (a==b || a==c || a==i || (i<initial && a>=initial)) continue;
            if (1+max({obj[a].depth,obj[b].depth,obj[c].depth})>=obj[i].depth) continue;
            if (!close(abs(p(i)+p(a)-2.*p(b))-abs(p(a)-p(i))) ||
                !close(abs(p(i)+p(a)-2.*p(c))-abs(p(a)-p(i)))) continue;
            try {
                int k=add("circumcircle",{a,b,c});
                // An identical circle may have been sampled in this trial.
                // Give it the same input-only definition across trials.
                if (i<initial && k>=initial && inputHelpers.insert(k).second) {
                    obj[k].op="circumcircle";
                    obj[k].args={a,b,c};
                    obj[k].depth=max({obj[a].depth,obj[b].depth,obj[c].depth});
                }
            } catch (Invalid&) {}
        }
    }

    // Keep input definitions independent of the random part of a trial.
    auto eligible=[&](int j) {
        return j<initial || inputHelpers.contains(j);
    };
    // Rewrites change dependencies, never the stored samples. Cache
    // numerical matches in traversal order, but rerank on every pass.
    struct Candidate { const char* op; int target,a,b; };
    vector<Candidate> candidates;
    vector<pair<int,Ids>> anchors;
    size_t indexed=0;
    auto propose=[&](const char* op,int a,int b,auto value) {
        auto z=value(0);
        if (!isfinite(z.real())) return;
        for (auto it=ranges::lower_bound(lookup,pair{z.real()-eps,-1});
             it!=lookup.end() && it->first<=z.real()+eps;++it) {
            int i=it->second;
            if (i==a || i==b) continue;
            bool same=true;
            for (int s=0;s<samples;s++) if (!close(abs(value(s)-p(i,s)))) {
                same=false;
                break;
            }
            if (!same) continue;
            candidates.push_back({op,i,a,b});
        }
    };
    do {
        changed=false;
        int end=obj.size();
        for (int i=fixed;i<end;i++) changed |= rules.apply(*this,i,inputHelpers);
        if (indexed!=obj.size()) {
            // Rules can append helper lines or circles.
            candidates.clear();
            indexed=obj.size();
            auto lines=ofType('L'), circles=ofType('C');
            anchors.clear();
            for (int i=roots;i<int(obj.size());i++) {
                auto& o=obj[i];
                if (o.type!='L' && o.op!="circumcircle") continue;
                // Preserve independent slots and input-only dependencies.
                if (i<fixed && o.op!="line" && o.op!="circumcircle") continue;
                Ids incident;
                for (int a:points) {
                    if ((i<fixed && a>=i) || (eligible(i) && !eligible(a))) continue;
                    if (on(a,i)) incident.push_back(a);
                }
                if (incident.size()>o.args.size() || o.op!="line")
                    anchors.emplace_back(i,move(incident));
            }
            for (int a:points) {
                for (int k:circles) if (on(a,k))
                    propose("antipode",k,a,[&](int s){return 2.*p(k,s)-p(a,s);});
                for (int b:points) if (a!=b) {
                    if (a<b) propose("midpoint",a,b,[&](int s){return (p(a,s)+p(b,s))*.5;});
                    propose("reflect_point",a,b,[&](int s){return 2.*p(b,s)-p(a,s);});
                }
                for (int l:lines) {
                    auto foot=[&](int s){return obj[l].value[s].project(p(a,s));};
                    propose("foot",a,l,foot);
                    propose("reflect_line",a,l,[&](int s){return 2.*foot(s)-p(a,s);});
                }
            }
        }
        for (const auto& [i,pointsOnCurve]:anchors)
            changed |= chooseAnchors(*this,i,pointsOnCurve);
        for (auto [op,i,a,b]:candidates) {
            if (i<fixed) continue;
            if (eligible(i) && (!eligible(a) || !eligible(b))) continue;
            changed |= improve(*this,i,op,{a,b});
        }
        // A shorter parent can shorten all its descendants as well.
        Ids order(obj.size());
        iota(order.begin(),order.end(),0);
        ranges::sort(order,{},[&](int i){return obj[i].depth;});
        for (int i:order) if (i>=roots && obj[i].op!="point") {
            int depth=depthOf(obj,obj[i].type,obj[i].args);
            changed |= obj[i].depth!=depth;
            obj[i].depth=depth;
        }
    } while (changed);

    // A better definition may reference a later object. Restore topological
    // order, including any new circle, before closure and report generation.
    Ids order,remap(obj.size(),-1);
    auto visit=[&](auto&& self,int i)->void {
        if (remap[i]>=0) return;
        for (int j:obj[i].args) self(self,j);
        remap[i]=order.size();
        order.push_back(i);
    };
    for (int i=0;i<initial;i++) visit(visit,i);
    initial=order.size();
    for (int i=0;i<count;i++) visit(visit,i);
    vector<Object> sorted;
    for (int i:order) {
        auto& o=obj[i];
        for (int& j:o.args) j=remap[j];
        if (o.twin>=0) o.twin=remap[o.twin];
        sorted.push_back(move(o));
    }
    obj=move(sorted);
    for (auto& [_,i]:names) i=remap[i];
    for (auto& goal:goals) for (int& i:goal.ids) i=remap[i];
}

// A locally equivalent substitution can amplify roundoff in a distant
// descendant. Commit only if the whole graph replays from the same roots.
void Scene::simplify(const Rewrites& rules) {
    Scene candidate=*this;
    candidate.rewriteDefinitions(rules);
    if (candidate.replays()) *this=move(candidate);
}
} // namespace geo
