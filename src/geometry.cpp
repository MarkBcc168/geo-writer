#include "scene.hpp"

namespace geo {
const map<string,std::array<string,3>> tools = {
    {"line",{"LPP","A,B","line joining \\(A\\) and \\(B\\)"}},
    {"midpoint",{"PPP","A,B","midpoint of \\(\\overline{AB}\\)"}},
    {"perpendicular_bisector",{"LPP","A,B","perpendicular bisector of \\(\\overline{AB}\\)"}},
    {"perpendicular_line",{"LPL","A,l","line through \\(A\\) perpendicular to \\(\\ell\\)"}},
    {"parallel_line",{"LPL","A,l","line through \\(A\\) parallel to \\(\\ell\\)"}},
    {"angle_bisector",{"LPPP","B,A,C","internal angle bisector of \\(\\angle BAC\\)"}},
    {"external_bisector",{"LPPP","B,A,C","external angle bisector of \\(\\angle BAC\\)"}},
    {"reflect_line",{"PPL","A,l","reflection of \\(A\\) across \\(\\ell\\)"}},
    {"reflect_point",{"PPP","A,B","reflection of \\(A\\) across \\(B\\)"}},
    {"foot",{"PPL","A,l","foot of altitude from \\(A\\) to \\(\\ell\\)"}},
    {"parallelogram",{"PPPP","A,B,C","point \\(D\\) such that \\(ABCD\\) is a parallelogram"}},
    {"trapezoid",{"PPPP","A,B,C","point \\(D\\) such that \\(ABCD\\) is an isosceles trapezoid with \\(AB\\parallel CD\\)"}},
    {"circumcenter",{"PPPP","A,B,C","circumcenter of \\(\\triangle ABC\\)"}},
    {"orthocenter",{"PPPP","A,B,C","orthocenter of \\(\\triangle ABC\\)"}},
    {"incenter",{"PPPP","A,B,C","incenter of \\(\\triangle ABC\\)"}},
    {"excenter",{"PPPP","A,B,C","excenter of \\(\\triangle ABC\\) opposite to \\(A\\)"}},
    {"arc_midpoint",{"PPPP","B,A,C","midpoint of arc \\(\\widehat{BAC}\\) in the circumcircle of \\(\\triangle ABC\\)"}},
    {"opposite_arc_midpoint",{"PPPP","B,A,C","midpoint of arc \\(\\widehat{BC}\\) not containing \\(A\\) in the circumcircle of \\(\\triangle ABC\\)"}},
    {"circumcircle",{"CPPP","A,B,C","circumcircle of \\(\\triangle ABC\\)"}},
    {"incircle",{"CPPP","A,B,C","incircle of \\(\\triangle ABC\\)"}},
    {"diameter",{"CPP","A,B","circle with diameter \\(AB\\)"}},
    {"circle",{"CPP","A,B","circle with center \\(A\\) passing through \\(B\\)"}},
    {"tangent",{"LCP","w,A","tangent to circle \\(w\\) at \\(A\\)"}},
    {"antipode",{"PCP","w,A","point on \\(w\\) diametrically opposite to \\(A\\)"}},
    {"intersect",{"PLL","l_1,l_2","intersection of lines \\(\\ell\\_1\\) and \\(\\ell\\_2\\) "}},
    {"line_circle",{"PLCP","l,w,P","the second intersection of line \\(\\ell\\) and circle \\(w\\) other than \\(P\\)"}},
    {"circle_circle",{"PCCP","w_1,w_2,P","the second intersection of circles \\(w\\_1\\)  and \\(w\\_2\\)  other than \\(P\\)"}}
};

static Point unit(Point x) {
    if (abs(x)<1e-7) throw Invalid{};
    return x/abs(x);
}
Shape evaluate(const string& op,Shape a,Shape b,Shape c) {
    Point x=a.p,y=b.p,z=c.p,I{0,1};
    Point m=(x+y)*.5;
    if (op=="line") return {x,unit(y-x)};
    if (op=="midpoint") return {m};
    if (op=="perpendicular_bisector") return {m,I*unit(y-x)};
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
        double A=abs(z-y)*(op=="excenter"?-1:1),B=abs(v),C=abs(u);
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

bool valid(char type,const Shape& v) {
    return abs(v.p)<1e4 && abs(v.d)<=1.001 && v.r<1e4 && (type!='C' || v.r>=1e-6);
}
bool incident(Point p,char type,const Shape& curve) {
    Point delta=p-curve.p;
    return type=='C'?close(abs(delta),curve.r):close(cross(delta,curve.d));
}
bool Scene::on(int i,int j) const {
    for (int s=0;s<samples;s++)
        if (!incident(p(i,s),obj[j].type,obj[j].value[s])) return false;
    return true;
}
bool same(char type,Shape a,Shape b) {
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
    if ((op=="antipode" || op=="tangent") && types()=="PC") swap(a[0],a[1]);
    if (!tools.contains(op) || tools.at(op)[0].substr(1)!=types())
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
    Object o{name,op,a,tools.at(op)[0][0],0};
    o.depth=depthOf(obj,o.type,a);
    for (int s=0;s<samples;s++) {
        auto get=[&](int i){return obj[a[i]].value[s];};
        auto v=evaluate(op,get(0),get(1),a.size()==3?get(2):Shape{});
        if (!valid(o.type,v)) throw Invalid{};
        if ((op=="line_circle" || op=="circle_circle" || op=="trapezoid") &&
            close(abs(v.p-get(2).p))) throw Invalid{};
        o.value[s]=v;
    }
    for (int i=0;i<id;i++) if (obj[i].type==o.type) {
        // Only points require rejection on a single coincident sample.
        int count=0;
        for (int s=0;s<samples;s++) {
            if (same(o.type,obj[i].value[s],o.value[s])) count++;
            else if (o.type!='P') break;
        }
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
            if (o.op=="point") { replay.obj.push_back(o); continue; }
            if (replay.add(o.op,o.args,o.name)!=i) return false;
            for (int s=0;s<samples;s++)
                if (!same(o.type,o.value[s],replay.obj[i].value[s])) return false;
        }
    } catch (Invalid&) { return false; }
    return true;
}
} // namespace geo
