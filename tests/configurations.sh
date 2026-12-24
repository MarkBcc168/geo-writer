# Explicit constructions keep matching independent of the sampler.
cat >"$tmp/input" <<'GEO'
mode=proof
quadrilateral(A,B,C,D)
X=intersect(line(A,B),line(C,D))
Y=intersect(line(A,D),line(B,C))
M=midpoint(A,C)
N=midpoint(B,D)
K=midpoint(X,Y)
prove collinear(M,N,K)
GEO
check_proofs "$tmp/input"
grep -Fq " newton.gauss " "$tmp/out"

cat >"$tmp/input" <<'GEO'
mode=proof
cyclic_quadrilateral(A,B,C,D)
X=intersect(line(A,B),line(C,D))
Y=intersect(line(A,D),line(B,C))
Z=intersect(line(A,C),line(B,D))
O=circumcenter(A,B,C)
prove perpendicular(O,X,Y,Z)
GEO
check_proofs "$tmp/input"
grep -Fq " brocard " "$tmp/out"

cat >"$tmp/input" <<'GEO'
mode=proof
cyclic_quadrilateral(A,B,C,D)
k=circumcircle(A,B,C)
E=antipode(k,A)
F=antipode(k,C)
X=intersect(line(A,B),line(D,E))
Y=intersect(line(B,C),line(E,F))
Z=intersect(line(C,D),line(F,A))
prove collinear(X,Y,Z)
GEO
check_proofs "$tmp/input"
grep -Fq " pascal " "$tmp/out"

cat >"$tmp/input" <<'GEO'
mode=proof
quadrilateral(A,B,C,D)
E=midpoint(A,C)
F=midpoint(B,D)
X=intersect(line(A,B),line(D,E))
Y=intersect(line(B,C),line(E,F))
Z=intersect(line(C,D),line(F,A))
prove collinear(X,Y,Z)
GEO
check_proofs "$tmp/input"
grep -Fq " pappus " "$tmp/out"

cat >"$tmp/input" <<'GEO'
mode=proof
cyclic_quadrilateral(A,B,C,P)
X=foot(P,line(A,B))
Y=foot(P,line(B,C))
Z=foot(P,line(C,A))
prove collinear(X,Y,Z)
GEO
check_proofs "$tmp/input"
grep -Fq " simson " "$tmp/out"

cat >"$tmp/input" <<'GEO'
mode=proof
triangle(A,B,C)
X=foot(A,line(B,C))
Y=foot(B,line(C,A))
Z=foot(C,line(A,B))
M=midpoint(B,C)
N=midpoint(A,B)
K=midpoint(A,C)
prove cyclic(X,Y,Z,M)
prove cyclic(X,M,N,K)
GEO
check_proofs "$tmp/input"
grep -Fq " ninepoint.feet " "$tmp/out"

