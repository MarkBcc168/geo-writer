#include "prover.hpp"
#include <string_view>

namespace geo {
// Canonicalize before recording, then expose only the valid permutations to
// rule matching. This also makes repeated firings idempotent.
void Prover::fact(string k,Ids v,int why) {
    if (k=="bisect" && trueGoal(g,{"collinear",{v[0],v[1],v[2]}})) return;
    if (k=="incenter" && trueGoal(g,{"collinear",{v[1],v[2],v[3]}})) return;
    if (k=="parallel" && (v[0]==v[2] || v[0]==v[3] || v[1]==v[2] || v[1]==v[3] ||
        trueGoal(g,{"collinear",{v[0],v[1],v[2]}}))) return;
    if (k=="col" || k=="cyclic") ranges::sort(v);
    if (k=="circum" || k=="incircle") sort(v.begin()+1,v.end());
    if (k=="iso" || k=="mid" || k=="diameter") {
        if (v[1]>v[2]) swap(v[1],v[2]);
    }
    if ((k=="right" || k=="bisect") && v[0]>v[2]) swap(v[0],v[2]);
    if ((k=="mirror" || k=="touching") && v[0]>v[1]) swap(v[0],v[1]);
    bool pairs=k=="eq" || k=="parallel" || k=="perp";
    if (pairs) {
        if (v[0]>v[1]) swap(v[0],v[1]);
        if (v[2]>v[3]) swap(v[2],v[3]);
        if (tie(v[0],v[1])>tie(v[2],v[3])) { swap(v[0],v[2]); swap(v[1],v[3]); }
    }
    if (!known.emplace(k,v).second) return;
#ifdef GEO_CHECK
    if (k=="on" && !g.on(v[0],v[1])) throw logic_error(g.format(k,v));
    if (k=="eq" && !trueGoal(g,{k,v})) throw logic_error(g.format(k,v));
#endif
    changed=true;
    if (g.opt.proof) why=step(g.format(k,v),{why});
    int a=v[0],b=v[1],c=v.size()>2?v[2]:-1,d=v.size()>3?v[3]:-1;
    if (k=="member") circles[b].members[a]=why;
    if (k=="center") {
        auto& circle=circles[b];
        circle.center=a;
        circle.centerReason=why;
    }
    if (k=="feuerbach") unmarked[minmax(a,b)]=why;
    if (k=="contact") contacts[{a,b}]=why;
    if (k=="touching") circleContacts[{a,b}]={c,why};
    if (k=="tangent") circles[b].tangents.push_back({a,c,why});
    if (k=="diameter") circles[a].diameters.push_back({b,c,why});
    match.put(k,v,why);
    if (k=="bisect") bisectors.emplace(v,why);
    if (k=="bisector") bisectors.emplace(Ids{b,c,d,a},why);
    if (pairs) {
        for (int i=1;i<8;i++) {
            Ids w=v;
            if (i&1) swap(w[0],w[1]);
            if (i&2) swap(w[2],w[3]);
            if (i&4) rotate(w.begin(),w.begin()+2,w.end());
            match.put(k,w,why);
        }
    } else if (k=="crossing") {
        for (int mask=1;mask<8;mask++) {
            auto w=v;
            if (mask&1) swap(w[1],w[2]);
            if (mask&2) swap(w[3],w[4]);
            if (mask&4) rotate(w.begin()+1,w.begin()+3,w.end());
            match.put(k,w,why);
        }
    } else if (k=="pedal") match.put(k,{a,b,d,c},why);
    else if (k=="col" || k=="cyclic") {
        auto w=v;
        while (next_permutation(w.begin(),w.end())) match.put(k,w,why);
    } else if (k=="iso" || k=="mid" || k=="diameter")
        match.put(k,{a,c,b},why);
    else if (k=="right") match.put(k,{c,b,a},why);
    else if (k=="bisector") match.put(k,{a,d,c,b},why);
    else if (k=="bisect") match.put(k,{c,b,a,d},why);
    else if (k=="mirror" || k=="touching") match.put(k,{b,a,c},why);
    else if (k=="incenter" || k=="orth" || k=="circum" || k=="incircle") {
        auto w=v;
        sort(w.begin()+1,w.end());
        do match.put(k,w,why); while (next_permutation(w.begin()+1,w.end()));
    }

    if (k=="on") {
        for (int x:incidence[b]) {
            int id=g.opt.proof?step("two points on a line",{why,onReason.at({x,b})}):why;
            equation(angles,{{line(x,a),1},{b,-1}},id);
        }
        incidence[b].push_back(a);
        linesThrough[a].push_back(b);
        onReason[{a,b}]=why;
    } else if (k=="eq") {
        int i=line(a,b),j=line(c,d),x=root(i),y=root(j);
        if (x!=y) {
            if (g.opt.proof) why=step("merge equal lengths",{why,equal(i,x),equal(j,y)});
            parent[x]=y;
            link[x]=why;
        }
        if (a==c) fact("iso",{a,b,d},why);
        if (a==d) fact("iso",{a,b,c},why);
        if (b==c) fact("iso",{b,a,d},why);
        if (b==d) fact("iso",{b,a,c},why);
    } else if (k=="iso") fact("eq",{a,b,a,c},why);
    else if (k=="mid") equation(affine,relation("midpoint",v),why);
    else if (k=="col") {
        equation(angles,turn(v),why);
        equation(angles,turn({b,a,c}),why);
    } else if (k=="cyclic") {
        equation(angles,relation(k,v),why);
        equation(angles,relation(k,{a,c,b,d}),why);
    } else if (k=="parallel" || k=="perp" || k=="right") equation(angles,relation(k,v),why);
    else if (k=="turn") equation(angles,difference(turn({a,b,c}),turn({a,d,v[4]})),why);
}

void Prover::apply(const Rule& r,const Binding& b,const Ids& proof) {
    const auto& op=r.op;
    auto id=[&](char c){return b.at(c-'A');};
    // A guard can reject a degenerate case, never bind a new point.
    if (!r.unequal.empty()) {
        auto& v=r.unequal;
        for (char x:v) if (g.obj[id(x)].type!='P') return;
        for (int s=0;s<samples;s++) {
            auto length=[&](int i){return abs(g.p(id(v[i]),s)-g.p(id(v[i+1]),s));};
            if (close(length(0),length(2))) return;
        }
    }
    int why=g.opt.proof?step(r.unequal.empty()?r.name:r.name+" (unequal lengths sampled)",proof):1;
    if (op=="ang" || op=="vec" || op=="proj") {
        auto var=[&](string_view t){return t.size()==1?id(t[0]):line(id(t[0]),id(t[1]));};
        int axis=op=="proj"?var(r.terms.front()):-1;
        Row row;
        for (size_t i=op=="proj";i<r.terms.size();i++) {
            string_view token=r.terms[i];
            bool minus=token.starts_with('-');
            if (minus) token.remove_prefix(1);
            add(row,token=="90"?-1:var(token),minus?-1:1);
        }
        if (op=="proj") projection(axis,row,why);
        else equation(op=="ang"?angles:affine,row,why);
    } else {
        Ids args;
        for (char c:r.terms.front()) args.push_back(id(c));
        if (r.sampled && !trueGoal(g,{op,args})) return;
        fact(op,args,why);
    }
}

void Prover::seed(int i) {
    auto& o=g.obj[i];
    auto& k=o.op;
    if (k=="point") {
        if (!o.args.empty()) {
            int curve=o.args.front();
            fact(g.obj[curve].type=='L'?"on":"member",{i,curve},step(g.definition(i)));
        }
        return;
    }
    int a=o.args[0],b=o.args[1],c=o.args.size()>2?o.args[2]:-1;
    int why=step(g.definition(i));
    auto put=[&](string kind,Ids args){fact(kind,args,why);};
    auto on=[&](int p,int l){put(g.obj[l].type=='L'?"on":"member",{p,l});};
    // Index only explicit constructions. Expanding arbitrary collinear
    // triples into every possible intersection makes large joins expensive.
    if (k=="intersect" && g.obj[a].op=="line" && g.obj[b].op=="line") {
        auto& u=g.obj[a].args;
        auto& v=g.obj[b].args;
        put("crossing",{i,u[0],u[1],v[0],v[1]});
    }
    if (k=="foot" && g.obj[b].op=="line")
        put("pedal",{i,a,g.obj[b].args[0],g.obj[b].args[1]});
    if (k=="circumcenter") put("circum",{i,a,b,c});
    if (k=="line") { on(a,i); on(b,i); }
    else if (k=="midpoint") put("mid",{i,a,b});
    else if (k=="reflect_point") put("mid",{b,a,i});
    else if (k=="perpendicular_bisector" || k=="reflect_line") {
        put("mirror",k=="perpendicular_bisector"?Ids{a,b,i}:Ids{a,i,b});
    } else if (k=="foot") {
        put("foot",{i,a,b});
        on(i,b);
        equation(angles,{{line(a,i),1},{b,-1},{-1,-1}},why);
    } else if (k=="perpendicular_line" || k=="parallel_line") {
        on(a,i);
        Row row{{i,1},{b,-1}};
        if (k=="perpendicular_line") row[-1]=-1;
        equation(angles,row,why);
    } else if (k=="angle_bisector" || k=="external_bisector") {
        put("bisector",{i,a,b,c});
        on(b,i);
        equation(angles,{{i,2},{line(a,b),-1},{line(b,c),-1}},why);
    } else if (k=="parallelogram") {
        equation(affine,{{a,1},{c,1},{b,-1},{i,-1}},why);
        put("parallel",{a,b,c,i}); put("parallel",{a,i,b,c});
    } else if (k=="trapezoid") {
        put("parallel",{a,b,c,i}); put("cyclic",{a,b,c,i}); put("eq",{a,i,b,c});
    } else if (k=="circumcenter") {
        put("iso",{i,a,b}); put("iso",{i,b,c});
    } else if (k=="orthocenter") put("orth",{i,a,b,c});
    else if (k=="incenter" || k=="excenter") put("incenter",{i,a,b,c});
    else if (k=="arc_midpoint" || k=="opposite_arc_midpoint") {
        put("cyclic",{i,a,b,c}); put("iso",{i,a,c}); put("bisect",{a,b,c,i});
    }
    else if (k=="antipode") { on(b,a); on(i,a); put("diameter",{a,b,i}); }
    else if (k=="circumcircle" || k=="incircle") {
        bool circum=k=="circumcircle";
        if (!circum) put("incircle",{i,a,b,c});
        if (circum) { on(a,i); on(b,i); on(c,i); }
        string center=circum?"circumcenter":"incenter";
        auto vertices=o.args;
        ranges::sort(vertices);
        // A measured distance to an arbitrary line is not a proof
        // that it is an incircle side. Use defining vertices only.
        auto side=[&](int j) {
            auto& l=g.obj[j];
            return l.op=="line" && ranges::all_of(l.args,[&](int v){
                return ranges::find(vertices,v)!=vertices.end();
            });
        };
        for (int j=0;j<size;j++) if (active[j] && g.obj[j].op==center) {
            auto args=g.obj[j].args;
            ranges::sort(args);
            if (args==vertices) {
                put("center",{j,i});
                if (circum) continue;
                for (int h=0;h<size;h++) if (active[h] && g.obj[h].op=="foot" &&
                    g.obj[h].args[0]==j && side(g.obj[h].args[1])) on(h,i);
            }
        }
        if (circum) return;
        incircles.push_back(i);
    } else if (k=="diameter") { on(a,i); on(b,i); put("diameter",{i,a,b}); }
    else if (k=="circle") { put("center",{a,i}); on(b,i); }
    else if (k=="tangent") { on(b,a); on(b,i); put("tangent",{i,a,b}); }
    else if (k=="intersect" || k=="line_circle" || k=="circle_circle") {
        on(i,a); on(i,b);
        if (c>=0) { on(c,a); on(c,b); }
    }
}
} // namespace geo
