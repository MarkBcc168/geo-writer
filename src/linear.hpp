#pragma once
#include "scene.hpp"

namespace geo {
using Row = map<int,int>;
constexpr int prime=1000000007;
inline int field(long long value) {
    value%=prime;
    if (value>prime/2) value-=prime;
    if (value<-prime/2) value+=prime;
    return int(value);
}
inline int inverse(int a) {
    if (a==1 || a==-1) return a;
    int r=1;
    for (int n=prime-2;n;n>>=1) {
        if (n&1) r=field(1LL*r*a);
        a=field(1LL*a*a);
    }
    return r;
}
inline void add(Row& a,int i,long long c) {
    auto [it,_]=a.try_emplace(i,0);
    it->second=field(it->second+c);
    if (!it->second) a.erase(it);
}
inline Row& accumulate(Row& a,const Row& b,int factor=1) {
    if (factor) for (auto [i,c]:b) add(a,i,1LL*c*factor);
    return a;
}
inline Row difference(Row a,const Row& b) { accumulate(a,b,-1); return a; }

// A reduced query is remainder + a linear combination of input reasons.
// Carry the latter through elimination so the bound applies to the entire
// derivation, including any divisions made when normalizing pivots.
struct Reduction { Row remainder, reasons; };
struct Basis {
    map<int,Reduction> rows;
    bool trackReasons=true;
    int bound=0; // nonzero only for directions modulo 180 degrees
    // Lookup keys need only the normal form. Proofs still carry the
    // complete witness, including the angle coefficient bound.
    Row normalForm(Row r) const { return reduce(move(r),false).remainder; }
    Reduction reduce(Row r,bool witness=true) const {
        Row reasons;
        for (auto it=r.rbegin();it!=r.rend() && it->first>=0;) {
            int id=it->first, c=it->second;
            if (auto found=rows.find(id);found!=rows.end()) {
                // Direction pivots need not be units over the integers.
                // Leave the canonical residue instead of dividing an angle.
                int d=found->second.remainder.at(id);
                c=c/d-(c%d<0);
                accumulate(r,found->second.remainder,-c);
                if (witness) accumulate(reasons,found->second.reasons,c);
                it=make_reverse_iterator(r.lower_bound(id));
            } else ++it;
        }
        return {move(r),move(reasons)};
    }
    bool valid(const Reduction& r) const {
        if (!r.remainder.empty()) {
            if (!bound || r.remainder.rbegin()->first!=-1) return false;
            int right=r.remainder.at(-1);
            if (right%2 || abs(right)>bound) return false;
        }
        if (bound) for (auto [_,c]:r.reasons) if (abs(c)>bound) return false;
        return true;
    }
    bool proves(const Row& r) const { return valid(reduce(r)); }
    bool insert(Row r,int reason) {
        if (bound) return insertAngle(move(r),reason);
        auto [rest,used]=reduce(move(r));
        if (rest.empty() || rest.rbegin()->first<0) return false;
        auto [pivot,c]=*rest.rbegin();
        int scale=inverse(c);
        auto& entry=rows[pivot];
        accumulate(entry.remainder,rest,scale);
        if (!trackReasons) return true;
        entry.reasons[reason]=scale;
        accumulate(entry.reasons,used,-scale);
        return true;
    }

private:
    // Euclidean row operations retain integer witnesses. If a direct
    // relation arrives after its double, it replaces the weaker pivot
    // instead of being discarded as field-dependent.
    bool insertAngle(Row r,int reason) {
        Reduction incoming{move(r),{{reason,1}}};
        bool improved=false;
        while (!incoming.remainder.empty()) {
            auto [i,c]=*incoming.remainder.rbegin();
            if (i<0) break;
            if (c<0) {
                for (auto& [_,x]:incoming.remainder) x=-x;
                for (auto& [_,x]:incoming.reasons) x=-x;
                c=-c;
            }
            auto [it,fresh]=rows.try_emplace(i);
            auto& pivot=it->second;
            if (fresh) { pivot=move(incoming); return true; }
            if (c<pivot.remainder.at(i)) {
                swap(incoming,pivot);
                improved=true;
            }
            int q=incoming.remainder.at(i)/pivot.remainder.at(i);
            accumulate(incoming.remainder,pivot.remainder,-q);
            accumulate(incoming.reasons,pivot.reasons,-q);
        }
        return improved;
    }
};
} // namespace geo
