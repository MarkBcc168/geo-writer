#include "scene.hpp"

namespace geo {
const map<string,string> tools = {
    {"line","LPP"}, {"midpoint","PPP"}, {"perp_bisector","LPP"},
    {"perpendicular_line","LPL"}, {"parallel_line","LPL"},
    {"angle_bisector","LPPP"}, {"external_bisector","LPPP"},
    {"reflect_line","PPL"}, {"reflect_point","PPP"}, {"foot","PPL"},
    {"parallelogram","PPPP"}, {"trapezoid","PPPP"},
    {"circumcenter","PPPP"}, {"orthocenter","PPPP"},
    {"incenter","PPPP"}, {"excenter","PPPP"},
    {"arc_midpoint","PPPP"}, {"opposite_arc_midpoint","PPPP"},
    {"circumcircle","CPPP"}, {"incircle","CPPP"},
    {"diameter","CPP"}, {"circle","CPP"}, {"tangent","LCP"},
    {"antipode","PCP"},
    {"intersect","PLL"}, {"line_circle","PLCP"}, {"circle_circle","PCCP"}
};

static Point unit(Point x) {
    if (abs(x)<1e-7) throw Invalid{};
    return x/abs(x);
}
static Shape evaluate(const string& op, Shape a, Shape b, Shape c) {
    Point x=a.p,y=b.p,z=c.p, I{0,1};
    Point m=(x+y)*.5;
    if (op=="line") return {x,unit(y-x)};
    if (op=="midpoint") return {m};
    if (op=="perp_bisector") return {m,I*unit(y-x)};
    if (op=="perpendicular_line") return {x,I*b.d};
    if (op=="parallel_line") return {x,b.d};
    if (op=="foot") return {b.project(x)};
    if (op=="reflect_line") return {2.*b.project(x)-x};
    if (op=="reflect_point") return {2.*y-x};
    if (op=="diameter") return {m,{},abs(x-m)};
    if (op=="circle") return {x,{},abs(x-y)};
    if (op=="antipode") return {2.*x-y};
    if (op=="tangent") return {y,I*unit(y-x)};
    if (op=="intersect") {
        double t=cross(a.d,b.d);
        if (abs(t)<1e-6) throw Invalid{};
        return {x+a.d*(cross(y-x,b.d)/t)};
    }
    if (op=="line_circle") return {2.*a.project(y)-z};
    if (op=="circle_circle") return {2.*Shape{x,unit(y-x)}.project(z)-z};

    Point u=y-x,v=z-x;
    double area=cross(u,v);
    if (abs(cross(unit(u),unit(v)))<1e-6) throw Invalid{};
    if (op=="parallelogram") return {x+z-y};
    if (op=="trapezoid") return {z+2.*unit(u)*dot(m-z,unit(u))};
    if (op=="angle_bisector") return {y,unit(unit(x-y)+unit(z-y))};
    if (op=="external_bisector") return {y,unit(unit(x-y)-unit(z-y))};
    if (op=="incenter" || op=="excenter" || op=="incircle") {
        double A=abs(z-y)*(op=="excenter"?-1:1), B=abs(v), C=abs(u);
        Point o=(A*x+B*y+C*z)/(A+B+C);
        if (op=="incircle") return {o,{},abs(cross(o-x,unit(u)))};
        return {o};
    }
    Point o=x+I*(norm(v)*u-norm(u)*v)/(2*area);
    if (op=="circumcircle") return {o,{},abs(x-o)};
    if (op=="circumcenter") return {o};
    if (op=="orthocenter") return {x+y+z-2.*o};
    if (op=="arc_midpoint" || op=="opposite_arc_midpoint") {
        Point w=I*unit(z-x);
        if (dot(y-x,w)<0) w=-w;
        return {o+(op=="arc_midpoint"?1.:-1.)*abs(x-o)*w};
    }
    throw logic_error("no evaluator for "+op);
}

bool Scene::on(int i,int j) const {
    for (int s=0;s<samples;s++) {
        auto b=obj[j].value[s];
        Point delta=p(i,s)-b.p;
        if (obj[j].type=='C' ? !close(abs(delta),b.r) : !close(cross(delta,b.d))) return false;
    }
    return true;
}
static bool same(char type,Shape a,Shape b) {
    if (type=='L') return close(cross(a.d,b.d)) && close(cross(a.p-b.p,b.d));
    return close(abs(a.p-b.p)) && close(a.r,b.r);
}

int Scene::add(string op,Ids a,string name) {
    auto types=[&] {
        string t;
        for (int i:a) t+=obj.at(i).type;
        return t;
    };
    if (op=="intersect") {
        if (types()=="CLP") swap(a[0],a[1]);
        if (types()=="LCP") op="line_circle";
        if (types()=="CCP") op="circle_circle";
    }
    if (op=="circle" && types()=="PPP") op="circumcircle";
    if (op=="antipode" && types()=="PC") swap(a[0],a[1]);
    if (!tools.contains(op) || tools.at(op).substr(1)!=types())
        throw runtime_error("unknown construction or wrong arguments: "+op);
    if (set<int>(a.begin(),a.end()).size()!=a.size()) throw Invalid{};
    if ((op=="antipode" || op=="tangent") && !on(a[1],a[0])) throw Invalid{};
    if ((op=="line_circle" || op=="circle_circle") && (!on(a[2],a[0]) || !on(a[2],a[1])))
        throw Invalid{};
    int id=obj.size();
    if (name.empty()) {
        name="_"+to_string(id);
        while (names.contains(name)) name+="_";
    }
    Object o{name,op,a,tools.at(op)[0],0};
    for (int i:a) o.depth=max(o.depth,obj[i].depth);
    if(tools.find(o.op)->second.front() == 'P') 
        o.depth += 1;
    for (int s=0;s<samples;s++) {
        auto get=[&](int i){return obj[a[i]].value[s];};
        auto v=evaluate(op,get(0),get(1),a.size()==3?get(2):Shape{});
        if (!(abs(v.p)<1e4 && abs(v.d)<=1.001 && v.r<1e4) || (o.type=='C' && v.r<1e-6))
            throw Invalid{};
        if ((op=="line_circle" || op=="circle_circle" || op=="trapezoid") &&
            close(abs(v.p-get(2).p))) throw Invalid{};
        o.value[s]=v;
    }
    for (int i=0;i<id;i++) if (obj[i].type==o.type) {
        int count=0;
        for (int s=0;s<samples;s++) count+=same(o.type,obj[i].value[s],o.value[s]);
        if (count==samples) return i;
        if (count && o.type=='P') throw Invalid{}; // never form a zero-length segment
    }
    obj.push_back(o);
    return id;
}

bool Scene::replays() const {
    Scene replay(opt,0);
    replay.obj.assign(obj.begin(),obj.begin()+roots);
    try {
        for (int i=roots;i<int(obj.size());i++) {
            const auto& o=obj[i];
            for (int j:o.args) if (j<0 || j>=i) return false;
            if (replay.add(o.op,o.args,o.name)!=i) return false;
            for (int s=0;s<samples;s++)
                if (!same(o.type,o.value[s],replay.obj[i].value[s])) return false;
        }
    } catch (Invalid&) { return false; }
    return true;
}
} // namespace geo
