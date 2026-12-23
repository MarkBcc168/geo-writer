#!/bin/sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-c++}" -std=c++20 tests/linear.cpp -o "$tmp/linear"
"$tmp/linear"

check_proofs() {
    ./geo-writer --mode proof "$1" >"$tmp/out"
    if grep -Eq 'NOT PROVED|MISMATCH' "$tmp/out"; then
        cat "$tmp/out"
        exit 1
    fi
    test "$(grep -c ' PROVED$' "$tmp/out")" = "$(grep -c '^prove ' "$1")"
}
reject() {
    if ./geo-writer --points 0 >"$tmp/out" 2>&1; then
        echo "Unexpected success"
        exit 1
    fi
    grep -q 'error:' "$tmp/out"
}

check_proofs examples/proof.geo
grep -q 'circle.alternate' "$tmp/out"
cat >"$tmp/input" <<'EOF'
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
./geo-writer --points 0 --show-easy "$tmp/input" >"$tmp/out"
grep -Fq 'cyclic(A, B, C, D, E, F)' "$tmp/out"
test "$(grep -c '^cyclic(' "$tmp/out")" = 1

cat >"$tmp/input" <<'EOF'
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
./geo-writer --points 0 --show-easy "$tmp/input" >"$tmp/out"
grep -q 'isosceles trapezoid' "$tmp/out"
grep -q 'two right angles' "$tmp/out"
grep -q '90 degrees' "$tmp/out"

cat >"$tmp/input" <<'EOF'
triangle_side(A,B,C,X)
M=midpoint(B,C)
Y=midpoint(M,C)
Z=midpoint(B,M)
prove collinear(B,C,X)
prove collinear(X,Y,Z)
EOF
check_proofs "$tmp/input"
echo 'prove equal(A,B,A,C)' >>"$tmp/input"
./geo-writer --mode proof "$tmp/input" | grep -q 'NUMERICAL MISMATCH'

./geo-writer --points 0 --show-easy --scope used examples/triangle.geo >"$tmp/out"
grep -Fq 'collinear(A, C, E) [asymmetric] unused(B, F) [proved]' "$tmp/out"
./geo-writer --points 0 examples/triangle.geo | grep -q '^0 theorem groups'
./geo-writer --points 10 --trials 2 --seed 31 --symmetric-only --show-easy examples/triangle.geo >"$tmp/a"
./geo-writer --points 10 --trials 2 --seed 31 --symmetric-only --show-easy examples/triangle.geo >"$tmp/b"
cmp "$tmp/a" "$tmp/b"
grep -q 'Trial 2 seed 32' "$tmp/a"
grep -q '\[symmetric\]' "$tmp/a"
! grep -q '\[asymmetric\]' "$tmp/a"
echo 'triangle(A,B,C)' | ./geo-writer --only midpoint --points 5 --show-easy >"$tmp/out"
grep -q 'points 8' "$tmp/out"
! grep ' = ' "$tmp/out" | grep '^_' | grep -v 'midpoint'
reject <<'EOF'
triangle(A,B,C)
X=intersect(line(A,B),circle(A,B))
EOF
reject <<'EOF'
triangle(A,B,C)
X=tangent(circle(A,B),C)
EOF
reject <<'EOF'
triangle(A,B,C)
p=perpendicular_line(C,perpendicular_line(B,line(B,C)))
X=intersect(p,line(B,C))
EOF
reject <<'EOF'
triangle(A,B,C)
prove angle(A,A,B,B,C,A)
EOF
echo 'All tests passed'
