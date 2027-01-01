#include "generalize.hpp"

namespace geo {
string Generalization::describe(const Scene& catalog,const Ids& global) const {
    Ids ids;
    for (int i:args) ids.push_back(global[i]);
    string lhs=catalog.obj[global[target]].name+" = ";
    if (catalog.obj[global[target]].type=='C') return lhs+catalog.format(op,ids);
    if (catalog.obj[global[target]].type=='L') {
        if (op=="through_midpoint") return lhs+"line_through("+catalog.format("midpoint",ids)+")";
        if (op=="perpendicular_to") return lhs+"line_perpendicular("+catalog.format("line",ids)+")";
        return lhs+catalog.format(op,ids);
    }
    if (op.empty()) return lhs+catalog.format("point",ids,1);
    string curve;
    if (nestedLine()) {
        curve=op+"("+catalog.obj[ids[0]].name+", "+catalog.format("line",{ids[1],ids[2]})+")";
    } else curve=catalog.format(op,ids);
    return lhs+"point("+curve+")";
}

Generalizations::Generalizations(const Scene& scene,const vector<Group>& groups)
    :g(scene),through(g.obj.size()) {
    curves.resize(g.obj.size());
    for (auto& h:groups) if (h.kind==Collinear || h.kind==Cyclic)
        for (auto& term:h.terms) through[term.front()].push_back(&h);
}

namespace {
// Prefer a curve already present in the statement. Different expressions
// for the same locus give a single parameter, even if their anchors differ.
class Loci {
    const Scene& g;
    int point;
    vector<array<Shape,samples>> shapes;
public:
    vector<Generalization> choices;
    Loci(const Scene& scene,int i):g(scene),point(i) {}

    void add(string operation,Ids operands) {
        Generalization candidate{point,move(operation),move(operands)};
        const auto& op=candidate.op;
        const auto& args=candidate.args;
        char type=op.empty()?g.obj[args.front()].type:tools.at(op)[0][0];
        array<Shape,samples> values;
        try {
            for (int s=0;s<samples;s++) {
                auto get=[&](int j){return g.obj[args[j]].value[s];};
                auto& v=values[s];
                if (op.empty()) v=get(0);
                else if (candidate.nestedLine())
                    v=evaluate(op,get(0),evaluate("line",get(1),get(2),{}),{});
                else v=evaluate(op,get(0),get(1),args.size()==3?get(2):Shape{});
                if (!valid(type,v) || !incident(g.p(point,s),type,v)) return;
            }
        } catch (Invalid&) { return; }
        for (auto& other:shapes) {
            if ((other[0].r>0)!=(type=='C')) continue;
            int s=0;
            while (s<samples && same(type,values[s],other[s])) s++;
            if (s==samples) return;
        }
        shapes.push_back(values);
        choices.push_back(move(candidate));
    }

    // Look for implicit curves among the statement's independent points.
    // Screen by distances and directions before constructing a locus on
    // every sample. A circle need not have its center in the diagram.
    void implicit(const Ids& pts) {
        Point p=g.p(point);
        for (int a:pts) for (int b:pts) if (a<b) {
            Point x=g.p(a),y=g.p(b),u=x-p,v=y-p;
            if (close(cross(u,v))) add("line",{a,b});
            if (close(dot(u,v))) add("diameter",{a,b});
            if (close(abs(u),abs(v))) add("perpendicular_bisector",{a,b});
            if (close(abs(u),abs(x-y))) add("circle",{a,b});
            if (close(abs(v),abs(x-y))) add("circle",{b,a});
            for (int c:pts) {
                Point z=g.p(c);
                if (close(dot(z-p,y-x))) add("perpendicular_line",{c,a,b});
                if (c==a || c==b) continue;
                if (close(cross(z-p,y-x))) add("parallel_line",{c,a,b});
                if (close(cross(squaredDirection(p-z),(x-z)*(y-z)))) {
                    add("angle_bisector",{a,c,b});
                    add("external_bisector",{a,c,b});
                }
                if (b<c) add("incircle",{a,b,c});
            }
        }
    }
};
// Each line test retains at most one constraint from the definition.
// Never use a descendant as the anchor of a replacement.
vector<Generalization> lineChoices(const Scene& g,int i) {
    const auto& op=g.obj[i].op;
    const auto& args=g.obj[i].args;
    vector<Generalization> result;
    auto through=[&](int p){result.push_back({i,"line_through",{p}});};
    if (op=="line") {
        through(args[0]);
        through(args[1]);
    } else if (op=="perpendicular_bisector") {
        result.push_back({i,"through_midpoint",args});
        result.push_back({i,"perpendicular_to",args});
    } else if (op=="parallel_line" || op=="perpendicular_line") {
        through(args[0]);
        result.push_back({i,op=="parallel_line"?"line_parallel":"line_perpendicular",{args[1]}});
    } else if (op=="angle_bisector" || op=="external_bisector" || op=="tangent") through(args[1]);
    return result;
}
} // namespace

bool Generalizations::keep(const Group& group,const Ids& deps,vector<Generalization>& found) const {
    for (int i:deps) {
        const auto& target=g.obj[i];
        if (i>=g.initial && target.type=='L') {
            for (auto& candidate:lineChoices(g,i)) if (candidate.holds(g,group,deps)) {
                if (g.opt.filterGeneralizationsB) return false;
                found.push_back(move(candidate));
            }
        }
        if (i>=g.initial && target.type=='C' && target.op!="incircle") {
            // Keep one defining point, or the center. Only try a pencil
            // through two points if neither point suffices on its own.
            auto test=[&](string op,Ids args) {
                Generalization candidate{i,move(op),move(args)};
                if (!candidate.holds(g,group,deps)) return false;
                found.push_back(move(candidate));
                return true;
            };
            size_t before=found.size();
            Ids anchors;
            for (int j:target.args) {
                if (target.op=="circle" && j==target.args[0]) test("circle_centered",{j});
                else if (!test("circle_through",{j})) anchors.push_back(j);
            }
            for (int a:anchors) for (int b:anchors)
                if (a<b) test("circle_through",{a,b});
            if (found.size()!=before && g.opt.filterGeneralizationsB) return false;
        }
        if (target.type!='P') continue;
        bool constrainedRoot=i==3 && (g.start=="triangle_side" || g.start=="cyclic_quadrilateral");
        if (g.independent(i) && target.args.empty() && !constrainedRoot) continue;
        bool filter=i<g.initial?g.opt.filterGeneralizationsA:g.opt.filterGeneralizationsB;
        // A free point subsumes every one-dimensional relaxation. A slider
        // already has one degree of freedom, so only the plane is looser.
        Generalization plane{i,"",{}};
        if (plane.holds(g,group,deps)) {
            if (filter) return false;
            found.push_back(move(plane));
            continue;
        }
        if (g.independent(i)) continue;

        // IDs are topological. An independent object can occur later than
        // the target, including after simplification and interning.
        vector<bool> dependent(g.obj.size());
        dependent[i]=true;
        for (int j=i+1;j<int(g.obj.size());j++)
            for (int k:g.obj[j].args) if (dependent[k]) dependent[j]=true;
        Loci loci(g,i);
        Ids points;
        for (int j=0;j<g.roots;j++) points.push_back(j);
        for (int j:deps) if (j>=g.roots && !dependent[j]) {
            if (g.obj[j].type=='P') points.push_back(j);
            else loci.add("",{j});
        }
        // Reuse the maximal lines and circles from coincidence detection.
        // With cyclic search disabled, check triples in the statement directly.
        if (g.opt.disabledCoincidences.contains("cyclic"))
            for (int a:points) for (int b:points) if (a<b)
                for (int c:points) if (b<c) loci.add("circumcircle",{a,b,c});
        for (auto h:through[i]) {
            Ids anchors;
            int needed=h->kind==Collinear?2:3;
            for (auto& term:h->terms) {
                int j=term.front();
                if (!dependent[j]) anchors.push_back(j);
                if (int(anchors.size())==needed) {
                    loci.add(needed==2?"line":"circumcircle",anchors);
                    break;
                }
            }
        }
        loci.implicit(points);
        // Many statements reuse the same target. Cache incident curves once.
        if (!curves[i]) {
            curves[i].emplace();
            for (int j=0;j<int(g.obj.size());j++)
                if (g.obj[j].type!='P' && g.on(i,j)) curves[i]->push_back(j);
        }
        for (int j:*curves[i]) if (!dependent[j]) loci.add("",{j});
        for (auto& candidate:loci.choices)
            if (candidate.holds(g,group,deps)) {
                if (filter) return false;
                found.push_back(move(candidate));
            }
    }
    return true;
}
} // namespace geo
