#include "report.hpp"
#include "rewrite.hpp"
#include "bash.hpp"
#include "generalize.hpp"
#include <limits>
#include "equivalence.hpp"
#include <iterator>
#include <memory>

namespace geo {
namespace {
using Blocks=vector<Ids>;
// Match groups independently of enumeration order, the choice of first
// perpendicular family and simultaneous reversal of directed angles.
Blocks signature(const Group& group) {
    auto terms=group.terms;
    for (auto& t:terms) if ((t.size()==2 || group.right) && t.front()>t.back())
        swap(t.front(),t.back());
    if (group.kind==TangentLine) return terms;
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
    bool prepare(Group& group,const Scene& g,Group* image=nullptr) const {
        normalize(group);
        Group mirror=group;
        for (auto& t:mirror.terms) for (int& i:t) {
            i=g.obj[i].twin;
            if (i<0) return false;
        }
        normalize(mirror);
        bool same=signature(group)==signature(mirror);
        if (image) *image=move(mirror);
        return same;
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
                             group.kind==Length?"equal":group.kind==TangentLine?"tangent_line":
                             group.kind==TangentCircle?"tangent_circle":"angle";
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
    if (group.kind==TangentCircle) {
        int a=group.terms[0][0],b=group.terms[1][0];
        bool internal=false,external=false;
        for (int s=0;s<samples;s++) {
            auto x=g.obj[a].value[s],y=g.obj[b].value[s];
            if (abs(x.p-y.p)>max(x.r,y.r)) external=true;
            else internal=true;
        }
        return internal && external?" [variable contact]":internal?" [internally tangent]":" [externally tangent]";
    }
    if (group.right) return " [90 degrees]";
    if (group.kind==Angle) {
        auto p=group.points();
        if (p.size()!=4 || trueGoal(g,{"collinear",{p[0],p[1],p[2]}})) return "";
        // The four points are unordered. Try the three opposite-side
        // pairings, checking all samples to exclude accidental matches.
        bool iso=false;
        for (int j=1;j<4;j++) {
            Ids q=p;
            swap(q[1],q[j]);
            if (!trueGoal(g,{"parallel",q})) continue;
            if (trueGoal(g,{"parallel",{q[0],q[2],q[1],q[3]}}) ||
                trueGoal(g,{"parallel",{q[0],q[3],q[1],q[2]}})) return " [parallelogram]";
            iso=trueGoal(g,{"cyclic",q});
        }
        return iso?" [isosceles trapezoid]":"";
    }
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
    if (tangency(group.kind))
        return g.format(group.kind==TangentLine?"tangent_line":"tangent_circle",
                        {group.terms[0][0],group.terms[1][0]});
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
    if (tangency(group.kind)) {
        if (prover.prove({group.kind==TangentLine?"tangent_line":"tangent_circle",
                          {group.terms[0][0],group.terms[1][0]}})) return {{0,1}};
        return {{0},{1}};
    }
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
// A formulation is a complete statement of the outstanding claim.
// Score the union of dependencies so shared constructions count once.
struct Formulation {
    Group group;
    bool symmetric;
    Ids deps,missing;
    int steps=0,depth=0;
    bool expanded=false;
    auto cost() const {
        return tuple{!symmetric,-int(missing.size()),steps,depth,group.terms.size()};
    }
};

Formulation evaluate(const Scene& g,const LineIndex& index,Group group) {
    bool symmetric=index.prepare(group,g);
    auto points=group.points(),deps=g.closure(points);
    auto missing=unused(g,points,deps);
    int depth=0;
    for (int i:points) depth=max(depth,g.obj[i].depth);
    int steps=ranges::count_if(deps,[&](int i){return i>=g.roots;});
    return {move(group),symmetric,move(deps),move(missing),steps,depth};
}

Group subset(const Group& group,Ids ids) {
    ranges::sort(ids);
    Group result{group.kind,{},0,group.right};
    for (int i:ids) {
        result.terms.push_back(group.terms[i]);
        if (i<group.split) result.split++;
    }
    return result;
}

vector<Formulation> variants(const Scene& g,const LineIndex& index,
                             const Group& group,const Blocks& blocks) {
    vector<Formulation> result;
    constexpr size_t limit=512;
    if (group.kind==Collinear || group.kind==Cyclic) {
        // Incidence is not pairwise equality. Remove a point only if a
        // proved subline/subcircle still has enough anchors to restore it.
        int m=group.kind==Cyclic?3:2;
        Ids all(group.terms.size());
        iota(all.begin(),all.end(),0);
        set<Ids> visited;
        auto trim=[&](auto&& self,const Ids& ids)->void {
            if (visited.size()>=limit || !visited.insert(ids).second) return;
            bool smaller=false;
            for (auto& block:blocks) {
                Ids common;
                ranges::set_intersection(ids,block,back_inserter(common));
                if (int(common.size())<=m) continue;
                for (int i:common) {
                    auto next=ids;
                    erase(next,i);
                    self(self,next);
                    smaller=true;
                    if (visited.size()>=limit) break;
                }
            }
            if (!smaller) result.push_back(evaluate(g,index,subset(group,ids)));
        };
        trim(trim,all);
    } else {
        // Pick one term from each proved class. For large products use
        // incremental dependency cost instead of exponential enumeration.
        size_t count=1;
        for (auto& b:blocks) {
            count*=b.size();
            if (count>limit) break;
        }
        Ids chosen;
        if (count<=limit) {
            for (size_t n=0;n<count;n++) {
                size_t code=n;
                chosen.clear();
                for (auto& b:blocks) {
                    chosen.push_back(b[code%b.size()]);
                    code/=b.size();
                }
                result.push_back(evaluate(g,index,subset(group,chosen)));
            }
        } else {
            for (auto& b:blocks) {
                int best=b.front();
                auto score=[&](int i){
                    auto ids=chosen;
                    ids.push_back(i);
                    return evaluate(g,index,subset(group,ids)).cost();
                };
                auto cost=score(best);
                for (int i:b) if (auto c=score(i);c<cost) { best=i; cost=c; }
                chosen.push_back(best);
            }
            result.push_back(evaluate(g,index,subset(group,chosen)));
        }
    }
    // If the swap interchanges two members of the same class, a
    // symmetric statement can require both. Keep that option available.
    if (result.empty() || ranges::none_of(result,&Formulation::symmetric)) {
        auto full=evaluate(g,index,group);
        if (result.empty()) result.push_back(move(full));
        else if (full.symmetric) {
            // Complete just the chosen terms under the involution,
            // keeping the dependencies of unrelated terms out.
            size_t n=result.size();
            for (size_t i=0;i<n;i++) {
                Group image;
                index.prepare(result[i].group,g,&image);
                set<Ids> wanted;
                auto include=[&](Ids t) {
                    if (t.size()==2 && t.front()>t.back()) swap(t.front(),t.back());
                    wanted.insert(t);
                };
                for (auto t:result[i].group.terms) include(t);
                for (auto t:image.terms) {
                    if (group.kind==Angle && ranges::find(group.terms,t)==group.terms.end())
                        swap(t.front(),t.back());
                    include(t);
                }
                Ids ids;
                for (int j=0;j<int(group.terms.size());j++) {
                    auto t=group.terms[j];
                    if (t.size()==2 && t.front()>t.back()) swap(t.front(),t.back());
                    if (wanted.contains(t)) ids.push_back(j);
                }
                auto candidate=evaluate(g,index,subset(group,ids));
                if (candidate.symmetric && candidate.cost()<full.cost()) full=move(candidate);
            }
            full.expanded=true;
            result.push_back(move(full));
        }
    }
    return result;
}
} // namespace

Ids Report::registerObjects(const Scene& g) {
    bool first=!catalog.roots;
    if (first) {
        catalog.start=g.start;
        catalog.roots=g.roots;
        catalog.names=g.names;
        catalog.obj.assign(g.obj.begin(),g.obj.begin()+g.roots);
        for (int i=0;i<g.initial;i++) catalog.names.emplace(g.obj[i].name,i);
    }
    int firstNew=first?0:int(catalog.obj.size());
    Ids ids(g.obj.size());
    iota(ids.begin(),ids.end(),0);
    // Helpers introduced by cleanup can change the prefix length and order.
    // Only the base vertices have guaranteed stable IDs across trials.
    for (int i=g.roots;i<int(g.obj.size());i++) {
        Object o=g.obj[i];
        for (int& j:o.args) j=ids[j];
        // Distinct parameters on the same curve are distinct objects.
        auto key=pair{o.op,o.op=="point"?Ids{i}:operands(o.op,o.args)};
        auto [it,fresh]=constructions.try_emplace(key,catalog.obj.size());
        ids[i]=it->second;
        if (fresh) {
            if (!first || i>=g.initial) {
                o.name="_"+to_string(ids[i]);
                while (catalog.names.contains(o.name)) o.name+="_";
            }
            catalog.names[o.name]=ids[i];
            // Compare descriptions from different trials on the same
            // five drawings. An invalid branch keeps a private identity.
            if (!first) {
                try {
                    if (o.op=="point") throw Invalid{};
                    for (int j:o.args) if (invalid.contains(j)) throw Invalid{};
                    for (int s=0;s<samples;s++) {
                        auto arg=[&](int k){return catalog.obj[o.args[k]].value[s];};
                        if ((o.op=="tangent" || o.op=="antipode") &&
                            !incident(arg(1).p,'C',arg(0))) throw Invalid{};
                        if ((o.op=="line_circle" || o.op=="circle_circle") &&
                            (!incident(arg(2).p,catalog.obj[o.args[0]].type,arg(0)) ||
                             !incident(arg(2).p,'C',arg(1)))) throw Invalid{};
                        o.value[s]=evaluate(o.op,arg(0),arg(1),o.args.size()==3?arg(2):Shape{});
                        if (!valid(o.type,o.value[s])) throw Invalid{};
                    }
                } catch (Invalid&) { invalid.insert(ids[i]); }
            }
            catalog.obj.push_back(move(o));
        }
    }
    // A partner may be registered later in this trial. Translate both
    // endpoints only after every local object has its catalog ID.
    for (int i=firstNew;i<int(catalog.obj.size());i++) {
        int& partner=catalog.obj[i].twin;
        if (partner>=0) partner=ids.at(partner);
    }
    return ids;
}

void Report::collect(Scene& g,const Rules& rules) {
    if (!g.opt.proof && g.opt.disabledCoincidences.size()==8) {
        if (!catalog.roots) registerObjects(g);
        return;
    }
    auto points=g.ofType('P');
    auto groups=detect(g,points);
    int firstImplicit=g.obj.size();
    if (!g.opt.proof) {
        auto tangent=findTangencies(g,groups);
        groups.insert(groups.end(),tangent.begin(),tangent.end());
    }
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
    // Discovery appends implicit lines and circles after the simplifier.
    // They have no descendants. In local mode choose the dependency scope
    // before proving it, using the same five-sample guard as normal cleanup.
    for (int i=firstImplicit;i<int(g.obj.size());i++) {
        Ids members;
        if (prover) members=prover->provedMembers(i);
        else for (int p:points) if (g.on(p,i)) members.push_back(p);
        chooseAnchors(g,i,move(members));
    }
    showEquivalents=g.opt.showEquivalents;
    auto global=registerObjects(g);
    auto recordContacts=[&] {
        // Include background contacts even if their statements are hidden,
        // disabled as a coincidence type or filtered by the report.
        for (auto [p,a,b]:prover->markedTangencies())
            directions[global[p]].join(global[a],global[b]);
    };
    if (!g.opt.local) recordContacts();
    auto display=selectGroups(groups,g.opt.disabledCoincidences);
    LineIndex index(groups,global);
    BashIndex bash(g);
    Generalizations generalizations(g,groups);
    map<Ids,vector<int>> batches;
    for (int i=0;i<int(display.size());i++) {
        index.prepare(display[i],g);
        if (display[i].terms.size()<2) continue;
        batches[g.opt.local?g.closure(display[i].points()):Ids{}].push_back(i);
    }
    for (auto& [scope,indices]:batches) {
        set<Ids> annotated;
        auto annotateOnce=[&](const Group& group) {
            Group fresh{group.kind,{}};
            for (auto& term:group.terms)
                if (annotated.insert(term).second) fresh.terms.push_back(term);
            if (!fresh.terms.empty()) record(g,fresh,global,*prover);
        };
        if (g.opt.local) {
            selectScope(scope);
            recordContacts();
        }
        EquivalenceIndex classes(*prover);
        struct Family {
            vector<Formulation> forms;
            long long score=numeric_limits<long long>::max();
        };
        map<int,Family> families;
        auto rank=[&](const Formulation& f) {
            // Kind is ordered by presentation preference.
            return tuple{g.opt.symmetric && !f.symmetric,f.group.kind,f.cost()};
        };
        for (int i:indices) {
            auto& group=display[i];
            auto blocks=proved(group,*prover);
            bool easy=blocks.size()==1 && blocks.front().size()==group.terms.size();
            if (easy) {
                if (g.opt.easy) {
                    auto form=evaluate(g,index,group);
                    auto& entry=families[i-int(display.size())];
                    entry.score=bash.score(form.group,form.deps);
                    entry.forms.push_back(move(form));
                }
                continue;
            }
            auto choices=variants(g,index,group,blocks);
            if (g.opt.symmetric && ranges::none_of(choices,&Formulation::symmetric)) continue;
            // Use the compact claim for matching, even if it takes a
            // larger formulation to make the symmetry visible.
            int id=classes.classify(choices.front().group);
            auto& [family,score]=families[id];
            for (auto& f:choices) score=min(score,bash.score(f.group,f.deps));
            if (g.opt.showEquivalents) {
                for (auto& choice:choices) family.push_back(move(choice));
            } else {
                auto best=ranges::min_element(choices,{},rank);
                if (family.empty()) family.push_back(move(*best));
                else if (rank(*best)<rank(family.front())) family.front()=move(*best);
            }
        }
        for (auto& [id,entry]:families) {
            auto& [family,score]=entry;
            if (score<g.opt.minimumBash) continue;
            auto best=ranges::min_element(family,{},rank);
            if (g.opt.symmetric && !best->symmetric) continue;
            auto named=[&](Group group) {
                for (auto& term:group.terms) for (int& point:term) point=global[point];
                return group;
            };
            auto primary=named(best->group);
            bool annotate=tangency(primary.kind) || primary.kind==Direction;
            auto shape=primary;
            if (annotate) for (auto& term:shape.terms) term={curveId(term)};
            auto key=tuple{primary.kind,signature(shape),annotate && id<0};
            if (seen.contains(key)) {
                if (annotate) annotateOnce(best->group);
                continue;
            }
            vector<Generalization> replacements;
            if (!generalizations.keep(best->group,best->deps,replacements)) continue;
            seen.insert(move(key));
            if (annotate) annotateOnce(best->group);
            Ids dependencies;
            auto render=[&](const Formulation& f) {
                for (int j:f.deps) dependencies.push_back(global[j]);
                Ids all(f.group.terms.size());
                iota(all.begin(),all.end(),0);
                return describe(catalog,named(f.group),all);
            };
            string marker=special(g,best->group);
            string text=render(*best)+marker;
            text+=best->symmetric?" [symmetric]":" [asymmetric]";
            if (!best->missing.empty()) text+=" "+g.format("unused",best->missing);
            auto count=ranges::count_if(best->deps,[&](int i){return g.obj[i].type=='P';});
            text+="  |  num_points("+to_string(count)+")";
            if (id<0) text+=" [proved]";
            for (auto& replacement:replacements) {
                for (int j:g.closure(replacement.args)) dependencies.push_back(global[j]);
                text+=replacement.target<g.initial?" [generalization A: ":" [generalization B: ";
                text+=replacement.describe(catalog,global)+"]";
            }
            if (g.opt.showBash) text+="  bash("+to_string(score)+")";
            if (g.opt.showEquivalents && family.size()>1) {
                set<pair<Kind,Blocks>> printed{{primary.kind,signature(primary)}};
                for (auto& f:family) {
                    if (f.expanded) continue;
                    auto other=named(f.group);
                    if (printed.emplace(other.kind,signature(other)).second)
                        text+="\n  equivalent: "+render(f);
                }
            }
            buckets[{!best->symmetric,best->missing.size(),!marker.empty() && !tangency(primary.kind),g.opt.sortBash?-score:0}].push_back(
                {move(text),annotate?primary.terms:Blocks{},move(dependencies),id<0});
        }
    }
}

void Report::print() const {
    const auto& g=catalog;
    Ids base(g.roots);
    iota(base.begin(),base.end(),0);
    if (g.start=="general") cout<<g.obj[0].name<<" = point()\n";
    else cout<<g.format(g.start,base)<<'\n';
    auto families=groupedEntries();
    set<int> used;
    for (auto& family:families) for (auto entry:family) {
        used.insert(entry->dependencies.begin(),entry->dependencies.end());
        for (auto& key:entry->curves) {
            auto& members=curves[alias.at(key)].members;
            used.insert(members.begin(),members.end());
        }
    }
    for (int i:g.closure(Ids(used.begin(),used.end()))) if (i>=g.roots) cout<<g.definition(i)<<'\n';
    size_t count=families.size();
    cout<<"\n"<<count<<(count==1?" theorem group\n":" theorem groups\n");
    writeEntries(cout,families);
}
} // namespace geo
