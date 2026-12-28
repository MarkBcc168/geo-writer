#include "scene.hpp"
#include <iterator>
#include <functional>
#include <numbers>

namespace geo {
vector<string> tokens(string line) {
    if (auto pos=line.find('#');pos!=string::npos) line.resize(pos);
    string split;
    for (char ch:line) {
        if (string("(),=").find(ch)!=string::npos) split+=string(" ")+ch+" ";
        else split+=ch;
    }
    istringstream in(split);
    return {istream_iterator<string>(in),{}};
}

void Scene::base(string kind,vector<string> labels) {
    if (kind=="triangle" && labels.size()==4) kind="triangle_side";
    if ((kind!="triangle" && kind!="triangle_side" && kind!="quadrilateral" &&
         kind!="cyclic_quadrilateral") || labels.size()!=(kind=="triangle"?3:4))
        throw runtime_error("expected a starting configuration");
    start=kind;
    for (auto& label:labels) {
        if (!names.emplace(label,roots).second) throw runtime_error("duplicate "+label);
        obj.push_back({label,"given",{},'P',0,roots});
        roots++;
    }
    auto draw=[&]{return generate_canonical<double,53>(rng);};
    for (int s=0;s<samples;s++) {
        for (int i=0;i<roots;i++) {
            double theta=(i+.6*draw())*2*std::numbers::pi/roots;
            Point v=polar(kind=="cyclic_quadrilateral"?1.:.65+.7*draw(),theta);
            if (i==3 && kind=="triangle_side") v=p(1,s)+(.2+.6*draw())*(p(2,s)-p(1,s));
            obj[i].value[s]={v};
        }
    }

}

void Scene::variable(string name,Ids args) {
    if (args.size()>1 || (!args.empty() && obj[args[0]].type=='P'))
        throw runtime_error("point expects no argument or one line or circle");
    general=true;
    if (!roots) { start="general"; roots=1; }
    int id=obj.size();
    Object point{name,id?"point":"given",args,'P',0,id};
    auto random=[&]{return generate_canonical<double,53>(rng);};
    for (int s=0;s<samples;s++) {
        Point x;
        if (args.empty()) x={2*random()-1,2*random()-1};
        else {
            auto k=obj[args[0]].value[s];
            if (obj[args[0]].type=='L') x=k.p+(4*random()-2)*k.d;
            else x=k.p+polar(k.r,2*std::numbers::pi*random());
        }
        for (int i=0;i<id;i++) if (obj[i].type=='P' && close(abs(x-p(i,s)))) throw Invalid{};
        point.value[s]={x};
    }
    names[name]=id;
    obj.push_back(move(point));
}

void Scene::parse(istream& input) {
    // Replay the whole configuration so descendants use the new parameters.
    // Continue the seed's random stream, without consuming another trial.
    const string source{istreambuf_iterator<char>(input),{}};
    constexpr int attempts=16;
    int furthest=0;
    for (int attempt=1;;attempt++) {
        int number=0;
        istringstream in(source);
        try {
            parseOnce(in,number);
            return;
        } catch (Invalid&) {
            furthest=max(furthest,number);
            if (attempt==attempts)
                throw runtime_error("invalid or degenerate construction on line "+to_string(furthest));
            Scene fresh(opt,0);
            fresh.rng=rng;
            *this=move(fresh);
        }
    }
}

void Scene::parseOnce(istream& input,int& number) {
    string line;
    while (getline(input,line)) {
        number++;
        auto t=tokens(line);
        if (t.empty()) continue;
        size_t pos=0;
        auto take=[&]() {
            if (pos==t.size()) throw runtime_error("unexpected end of line");
            return t[pos++];
        };
        auto expect=[&](string token) {
            if (take()!=token) throw runtime_error("expected "+token);
        };
        function<int()> expr=[&]() -> int {
            string key=take();
            if (pos==t.size() || t[pos]!="(") {
                if (!names.contains(key)) throw runtime_error("unknown object "+key);
                return names[key];
            }
            pos++;
            Ids a{expr()};
            while (pos<t.size() && t[pos]==",") { pos++; a.push_back(expr()); }
            expect(")");
            if (key=="perp_bisector") key="perpendicular_bisector";
            return add(key,a);
        };
        try {
            string key=take();
            if (t.size()>=4 && t[1]=="=" && t[2]=="point" && t[3]=="(") {
                if (names.contains(key)) throw runtime_error("duplicate "+key);
                pos=4;
                Ids args;
                if (pos<t.size() && t[pos]!=")") args.push_back(expr());
                expect(")");
                variable(key,move(args));
            } else if (!roots) {
                expect("(");
                vector<string> labels{take()};
                while (pos<t.size() && t[pos]==",") { pos++; labels.push_back(take()); }
                expect(")");
                base(key,labels);
            } else if (key=="prove") {
                string kind=take();
                expect("(");
                Ids ids{expr()};
                while (pos<t.size() && t[pos]==",") { pos++; ids.push_back(expr()); }
                expect(")");
                static const map<string,int> arity={{"collinear",3},{"cyclic",4},{"parallel",4},
                    {"perpendicular",4},{"equal",4},{"angle",6},{"midpoint",3},
                    {"tangent_line",2},{"tangent_circle",2}};
                if (!arity.contains(kind) || int(ids.size())!=arity.at(kind))
                    throw runtime_error("invalid goal "+kind);
                if (kind=="tangent_line" || kind=="tangent_circle") {
                    if (obj[ids[0]].type!=(kind=="tangent_line"?'L':'C') || obj[ids[1]].type!='C')
                        throw runtime_error("wrong object types for "+kind);
                } else for (int i:ids) if (obj[i].type!='P') throw runtime_error("goals require points");
                auto distinct=[&](int offset,int length) {
                    auto begin=ids.begin()+offset;
                    return int(set<int>(begin,begin+length).size())==length;
                };
                bool valid=kind=="angle" ? distinct(0,3) && distinct(3,3) :
                    kind=="parallel" || kind=="perpendicular" || kind=="equal" ?
                    distinct(0,2) && distinct(2,2) : distinct(0,ids.size());
                if (!valid) throw runtime_error("degenerate goal "+kind);
                goals.push_back({kind,ids});
            } else {
                if (names.contains(key)) throw runtime_error("duplicate "+key);
                expect("=");
                int i=expr();
                names[key]=i;
                if (obj[i].name.starts_with("_") && !names.contains(obj[i].name)) obj[i].name=key;
            }
            if (pos!=t.size()) throw runtime_error("trailing tokens");
        } catch (runtime_error& e) {
            throw runtime_error("line "+to_string(number)+": "+e.what());
        }
    }
    if (!roots) throw runtime_error("empty input");
    if (ofType('P').size()<2) throw runtime_error("need at least two points");
    initial=obj.size();
    // Anonymous subexpressions and private names stay available for
    // explicit references and proofs. A public alias opts an object in.
    for (int i=0;i<initial;i++) excluded.insert(i);
    for (auto& [name,i]:names) if (!name.starts_with("_")) excluded.erase(i);
    if (!opt.swap.empty()) {
        applySymmetry();
        for (int i=0;i<initial;i++) if (excluded.contains(i))
            excluded.insert(obj[i].twin);
    }
}

void Scene::mirror(int id) {
    if (obj[id].twin>=0) return;
    Ids a=obj[id].args;
    for (int& i:a) i=obj[i].twin;
    int other=add(obj[id].op,a);
    obj[id].twin=other;
    obj[other].twin=id;
}
Ids Scene::closure(Ids a) const {
    set<int> used(a.begin(),a.end());
    for (int i=int(obj.size())-1;i>=roots;i--)
        if (used.contains(i)) used.insert(obj[i].args.begin(),obj[i].args.end());
    return {used.begin(),used.end()};
}
string Scene::format(string op,const Ids& a,const int depth) const {
    string result=op+"(";
    for (int i:a) {
        if (result.back()!='(') result+=", ";
        result+= (depth > 0 && !independent(i) && obj[i].name.starts_with("_")) ? 
            format(obj[i].op,obj[i].args,depth-1) : obj[i].name;
    }
    return result+")";
}
string Scene::definition(int i) const {
    return obj[i].name+" = "+ format(obj[i].op,obj[i].args,1);
}
Ids Scene::ofType(char type) const {
    Ids result;
    for (int i=0;i<int(obj.size());i++) if (obj[i].type==type) result.push_back(i);
    return result;
}

// Without forced symmetry, evaluate the swapped expressions in a scratch
// copy. Only original objects are eligible for the reported involution.
void Scene::identifyTwins() {
    if (!opt.swap.empty()) return;
    if (general) {
        for (auto& o:obj) o.twin=-1;
        return;
    }
    Scene scratch=*this;
    swap(scratch.obj[1].twin,scratch.obj[2].twin);
    for (int i=roots;i<int(obj.size());i++) {
        Ids args=obj[i].args;
        for (int& j:args) j=scratch.obj[j].twin;
        if (ranges::find(args,-1)!=args.end()) continue;
        try {
            int twin=scratch.add(obj[i].op,args);
            scratch.obj[i].twin=twin;
        } catch (Invalid&) {
            // A swapped construction can be undefined for this configuration.
        }
    }
    for (int i=0;i<int(obj.size());i++) {
        int j=scratch.obj[i].twin;
        if (j>=0 && j<int(obj.size()) && scratch.obj[j].twin==i) obj[i].twin=j;
    }
}

int Scene::pick(const Ids& pool) {
    Ids ids;
    for (int i:pool) if (!excluded.contains(i)) ids.push_back(i);
    if (ids.empty()) throw Invalid{};
    vector<double> weights;
    // Scale by the largest weight so even very deep pools stay sampleable.
    auto depth=[&](int i) {
        int j=obj[i].twin;
        return j<0?obj[i].depth:min(obj[i].depth,obj[j].depth);
    };
    int pivot=depth(ids.front());
    for (int i:ids) pivot=opt.depthPenalty>=1?min(pivot,depth(i)):max(pivot,depth(i));
    for (int i:ids) weights.push_back(pow(opt.depthPenalty,pivot-depth(i)));
    return ids[discrete_distribution<size_t>(weights.begin(),weights.end())(rng)];
}

int Scene::construct(const string& op) {
    Ids args;
    for (char type:tools.at(op)[0].substr(1)) {
        Ids pool=ofType(type);
        erase_if(pool,[&](int i){return ranges::find(args,i)!=args.end();});
        args.push_back(pick(pool));
    }
    if (op=="antipode" || op=="tangent" || op=="line_circle" || op=="circle_circle") {
        int circle=op=="line_circle"?args[1]:args[0];
        Ids pts=ofType('P');
        erase_if(pts,[&](int i){return !on(i,circle);});
        int known=pick(pts);
        args.back()=known;
        if (op=="line_circle" && !on(known,args[0])) {
            if (opt.disabled.contains("line")) throw Invalid{};
            auto pool=ofType('P');
            erase(pool,known);
            args[0]=add("line",{known,pick(pool)});
        }
        if (op=="circle_circle") {
            auto pool=ofType('C');
            erase_if(pool,[&](int i){return i==circle || !on(known,i);});
            args[1]=pick(pool);
        }
    }
    return add(op,args);
}

void Scene::generate() {
    map<string, int> op_to_weight = {
        {"line", 9},
        {"intersect", 9},
        {"circumcircle", 9},
        {"diameter", 3},
        {"circle", 3},
        {"line_circle", 3},
        {"circle_circle", 3}
    };
    vector<string> enabled;
    vector<double> weights;
    for (auto& [op,sig]:tools) if (!opt.disabled.contains(op)) {
        enabled.push_back(op);
        weights.push_back(op_to_weight.contains(op) ? op_to_weight[op] : 1);
    }
    int remaining=opt.points;
    if (enabled.empty()) {
        if (remaining) cerr<<"warning: exhausted enabled constructions\n";
        return;
    }
    discrete_distribution<size_t> choose(weights.begin(),weights.end());
    int misses=0;
    // Only new points count toward the request. Keep a stall guard for
    // tool sets that cannot produce another point, such as only=line.
    while (remaining>0 && misses<500) {
        int old=obj.size();
        try {
            auto& op=enabled[choose(rng)];
            int id=construct(op);
            if (id<old && !excluded.contains(id)) throw Invalid{};
            if (!opt.swap.empty()) {
                int end=obj.size();
                for (int i=old;i<end;i++) mirror(i);
            }
            // Only a successful independent construction unlocks an input.
            excluded.erase(id);
            if (!opt.swap.empty()) excluded.erase(obj[id].twin);
            int added=0;
            for (size_t i=old;i<obj.size();i++) added+=obj[i].type=='P';
            remaining-=added;
            misses=added?0:misses+1;
        } catch (Invalid&) {
            obj.resize(old);
            misses++;
        }
    }
    if (remaining>0) cerr<<"warning: exhausted enabled constructions\n";
}
} // namespace geo
