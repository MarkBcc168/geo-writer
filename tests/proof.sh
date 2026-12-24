cat >"$tmp/input" <<'EOF'
mode = proof

triangle(A,B,C)
M = midpoint(B,C)
N = midpoint(A,C)
H = orthocenter(A,B,C)
D = foot(A,line(B,C))
E = foot(B,line(A,C))
O = circumcenter(A,B,C)
T = tangent(circumcircle(A,B,C),A)
X = intersect(T,line(B,C))
prove parallel(M,N,A,B)
prove cyclic(A,B,D,E)
prove perpendicular(C,H,A,B)
prove equal(O,A,O,C)
prove angle(X,A,B,A,C,B)
EOF
check_proofs "$tmp/input"

# Exercise the alternate segment rule without a named circumcenter.
cat >"$tmp/input" <<'GEO'
mode=proof
triangle(A,B,C)
T=tangent(circumcircle(A,B,C),A)
X=intersect(T,line(B,C))
prove angle(X,A,B,A,C,B)
GEO
check_proofs "$tmp/input"
grep -q 'circle.alternate' "$tmp/out"
cat >"$tmp/input" <<'EOF'
mode = proof
triangle(A,B,C)
M=midpoint(A,B)
l=line(C,M)
P=foot(A,l)
Q=foot(B,l)
prove midpoint(M,P,Q)
EOF
check_proofs "$tmp/input"
grep -q 'both projections' "$tmp/out"

cat >"$tmp/input" <<'EOF'
mode = proof
triangle(A,B,C)
I=incenter(A,B,C)
J=excenter(A,B,C)
H=orthocenter(A,B,C)
U=reflect_line(H,line(B,C))
O=circumcenter(A,B,C)
M=midpoint(B,C)
X=intersect(line(A,I),circumcircle(A,B,C),A)
V=intersect(circle(B,A),circle(C,A),A)
W=reflect_line(A,line(B,C))
prove equal(V,B,B,A)
prove cyclic(A,B,C,U)
prove equal(X,B,X,C)
prove angle(B,A,I,I,A,C)
prove perpendicular(O,M,B,C)
prove collinear(A,I,J)
EOF
check_proofs "$tmp/input"
cat >"$tmp/input" <<'EOF'
mode = proof
cyclic_quadrilateral(A,B,C,D)
K=circumcircle(A,B,C)
M=midpoint(C,D)
N=midpoint(B,C)
E=intersect(line(A,M),K,A)
F=intersect(line(A,N),K,A)
prove cyclic(A,B,C,D)
prove cyclic(B,D,E,F)
EOF
check_proofs "$tmp/input"
{ echo 'points = 0'; echo 'show_easy = true'; tail -n +2 "$tmp/input"; } | ./geo-writer >"$tmp/out"
grep -Fq 'cyclic(A, B, C, D, E, F)' "$tmp/out"
test "$(grep -c '^cyclic(' "$tmp/out")" = 1

cat >"$tmp/input" <<'EOF'
mode = proof
quadrilateral(A,B,C,D)
T=trapezoid(A,B,C)
P=parallelogram(B,C,D)
X=foot(B,line(A,C))
Y=foot(D,line(A,C))
Z=intersect(diameter(A,B),line(A,D),A)
prove parallel(A,B,C,T)
prove equal(A,T,B,C)
prove parallel(B,P,C,D)
prove perpendicular(A,Z,B,Z)
EOF
check_proofs "$tmp/input"
{ echo 'points = 0'; echo 'show_easy = true'; tail -n +2 "$tmp/input"; } | ./geo-writer >"$tmp/out"
grep -q 'isosceles trapezoid' "$tmp/out"
grep -q 'two right angles' "$tmp/out"
grep -q '90 degrees' "$tmp/out"

cat >"$tmp/input" <<'EOF'
mode = proof
triangle_side(A,B,C,X)
M=midpoint(B,C)
Y=midpoint(M,C)
Z=midpoint(B,M)
prove collinear(B,C,X)
prove collinear(X,Y,Z)
EOF
check_proofs "$tmp/input"
echo 'prove equal(A,B,A,C)' >>"$tmp/input"
./geo-writer "$tmp/input" | grep -q 'NUMERICAL MISMATCH'

# Regression goals reduced from the small seeded trial suite.
cat >"$tmp/input" <<'EOF'
mode=proof
triangle(A,B,C)
I=incenter(A,B,C)
J=incenter(B,I,A)
K=incenter(C,I,A)
M=midpoint(B,A)
D=reflect_point(C,A)
T=trapezoid(C,A,B)
P=parallelogram(B,C,A)
Q=parallelogram(B,C,P)
R=parallelogram(C,Q,A)
S=reflect_point(P,C)
V=reflect_point(A,B)
W=midpoint(C,V)
prove angle(B,A,I,J,A,K)
prove angle(A,C,M,D,T,B)
prove parallel(Q,R,S,W)
EOF
check_proofs "$tmp/input"
