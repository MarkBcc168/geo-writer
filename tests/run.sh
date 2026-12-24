#!/bin/sh
set -eu
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
"${CXX:-c++}" -std=c++20 tests/linear.cpp -o "$tmp/linear"
"$tmp/linear"

check_proofs() {
    ./geo-writer "$1" >"$tmp/out"
    if grep -Eq 'NOT PROVED|MISMATCH' "$tmp/out"; then
        cat "$tmp/out"
        exit 1
    fi
    test "$(grep -c ' PROVED$' "$tmp/out")" = "$(grep -c '^prove ' "$1")"
}
reject() {
    if ./geo-writer >"$tmp/out" 2>&1; then
        echo "Unexpected success"
        exit 1
    fi
    grep -q 'error:' "$tmp/out"
}

check_proofs examples/proof.geo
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

sed -n '/^triangle(/,$p' examples/triangle.geo >"$tmp/base"
{ echo 'points = 0'; echo 'show_easy = true'; echo 'scope = used'; cat "$tmp/base"; } |
    ./geo-writer >"$tmp/out"
grep -Fq 'collinear(A, C, E) [asymmetric] unused(B, F) [proved]' "$tmp/out"
{ echo 'points = 0'; cat "$tmp/base"; } | ./geo-writer | grep -q '^0 theorem groups'
cat >"$tmp/run.geo" <<'EOF'
# Repeated runs
points=10
trials = 2
seed = 31 # first trial
symmetry = B, C
symmetric_only = true
show_easy = true
bound = 10000
rules = rules
EOF
cat "$tmp/base" >>"$tmp/run.geo"
./geo-writer "$tmp/run.geo" >"$tmp/a"
./geo-writer <"$tmp/run.geo" >"$tmp/b"
cmp "$tmp/a" "$tmp/b"
test "$(grep -c 'theorem groups$' "$tmp/a")" = 1
if grep -q '^Trial ' "$tmp/a"; then exit 1; fi
grep -q '\[symmetric\]' "$tmp/a"
if grep -q '\[asymmetric\]' "$tmp/a"; then exit 1; fi
./geo-writer >"$tmp/out" <<'EOF'
mode = generate
only = midpoint, orthocenter
disable = orthocenter
points = 5
show_easy = true
triangle(A,B,C)
EOF
test "$(grep -c '^_.* = midpoint(' "$tmp/out")" = 5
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
./geo-writer <"$tmp/base" >"$tmp/out"
{ echo 'seed=1'; echo 'points=50'; cat "$tmp/base"; } | ./geo-writer | cmp "$tmp/out" -
if grep -q 'proved: none' "$tmp/out"; then exit 1; fi

# Adding an alias for the arm PQ must not introduce another angle or line.
./geo-writer >"$tmp/out" <<'EOF'
points=0
show_easy=true
trials=3
triangle(X,P,Q)
R=midpoint(P,Q)
Y=foot(X,line(P,Q))
Z=midpoint(X,P)
EOF
test "$(grep -c '^collinear(P, Q, R, Y)' "$tmp/out")" = 1
test "$(grep -c '^[(]line(X, Y)) perp (line(P, Q))' "$tmp/out")" = 1
if grep -E 'line[(]P, R[)]|angle[(](X, P, R|R, P, X)[)]' "$tmp/out"; then exit 1; fi

# Many trials reuse local ID 3 for different midpoints. Each distinct
# construction and its collinearity should appear once across the run.
./geo-writer >"$tmp/out" <<'EOF'
trials=100
points=1
only=midpoint
show_easy=true
triangle(A,B,C)
EOF
test "$(grep -c '^_.* = midpoint(' "$tmp/out")" = 3
test "$(grep -c '^collinear(' "$tmp/out")" = 3
test "$(grep '^_.* = ' "$tmp/out" | cut -d' ' -f1 | sort -u | wc -l)" -eq 3
grep -q '^6 theorem groups$' "$tmp/out"
for bad in 'seed = -1' 'points = 1.5' 'mode = unknown' 'show_easy = maybe' 'disable = blah' 'typo = 5'; do
    printf '%s\n' "$bad" 'triangle(A,B,C)' | reject
    grep -q 'line 1:' "$tmp/out"
done
reject <<'EOF'
points = 0
points = 1
triangle(A,B,C)
EOF
grep -q 'line 2: duplicate' "$tmp/out"
reject <<'EOF'
# Preserve construction line numbers
points = 0
triangle(A,B,C)
X = line(A,Z)
EOF
grep -q 'line 4:' "$tmp/out"
# A later trial must never move an asymmetric group above a symmetric one.
cat >"$tmp/filter" <<'EOF'
points=0
show_easy=true
triangle(A,B,C)
D=trapezoid(A,B,C)
M=midpoint(A,B)
N=midpoint(C,D)
EOF
{ echo 'trials=3'; echo 'symmetry=B,C'; cat "$tmp/filter"; } | ./geo-writer >"$tmp/out"
awk '
/\[symmetric\]|\[asymmetric\]/ {
    rank = /\[asymmetric\]/ ? 3 : 0
    if (/unused\([^)]+\)/) rank += 2
    else if (/\[90 degrees\]|\[isosceles trapezoid\]|\[two right angles\]/) rank++
    if (rank < previous) exit 1
    previous = rank
    seen[rank] = 1
}
END { if (!(2 in seen) || !(5 in seen)) exit 1 }
' "$tmp/out"
{ echo 'disable_coincidences = perpendicular, angle, equal'; cat "$tmp/filter"; } |
    ./geo-writer >"$tmp/out"
grep -Fq '(line(A, B) || line(C, D))' "$tmp/out"
if grep -Eq ' perp |^angle|^length' "$tmp/out"; then exit 1; fi
{ echo 'disable_coincidences = parallel, cyclic, collinear'; cat "$tmp/filter"; } |
    ./geo-writer >"$tmp/out"
test "$(grep -c ' perp ' "$tmp/out")" = 2
if grep -Eq '[|][|]|^cyclic|^collinear' "$tmp/out"; then exit 1; fi
reject <<'EOF'
disable_coincidences = typo
triangle(A,B,C)
EOF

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

# All four statements from the fixed trial reduce to two claims. Explicit
# replay makes the formerly generated objects additional input points.
./geo-writer tests/representatives.geo >"$tmp/compact"
grep -qx '2 theorem groups' "$tmp/compact"
grep -Fq '(line(A, M)) perp (line(_63, _64)) [symmetric] unused(E, F,' "$tmp/compact"
grep -Fq 'angle(_103, F, A) = angle(_104, E, A)' "$tmp/compact"
if grep -Eq 'equivalent:|^_57 =|^_58 =|^  proved:' "$tmp/compact"; then exit 1; fi
{ echo 'show_equivalents = false'; cat tests/representatives.geo; } | ./geo-writer | cmp "$tmp/compact" -
{ echo 'show_equivalents = true'; cat tests/representatives.geo; } | ./geo-writer >"$tmp/verbose"
grep -Fq 'equivalent: angle(_14, _104, E) = angle(_15, _103, F)' "$tmp/verbose"
grep -Fq 'equivalent: angle(A, M, B) = angle(_63, _64, C)' "$tmp/verbose"
grep -Fq 'equivalent: (line(E, F) || line(_63, _64))' "$tmp/verbose"
grep -q '^_57 = ' "$tmp/verbose"
grep -v '^  equivalent:' "$tmp/verbose" | sed -n '/theorem groups/,$p' >"$tmp/primary"
sed -n '/theorem groups/,$p' "$tmp/compact" | cmp "$tmp/primary" -

# The replay contains different proof scopes. An index
# must never reuse row IDs after the underlying basis has changed.
{ echo 'scope = used'; cat tests/representatives.geo; } | ./geo-writer >"$tmp/local"
grep -Fq '(line(A, M)) perp (line(_63, _64))' "$tmp/local"

# Remove the equal-chord rule to expose two scaled copies of the same
# unresolved length claim.
mkdir "$tmp/minimal"
echo 'midpoint.collinear mid MAB -> col MAB' >"$tmp/minimal/min.rules"
./geo-writer >"$tmp/affine" <<EOF
points=0
show_equivalents=true
rules=$tmp/minimal
disable_coincidences=angle,cyclic,parallel,perpendicular,collinear
triangle(A,B,C)
D=trapezoid(A,B,C)
E=trapezoid(A,C,B)
H=orthocenter(A,E,B)
K=orthocenter(A,D,C)
M=midpoint(H,B)
N=midpoint(K,C)
EOF
grep -qx '1 theorem groups' "$tmp/affine"
grep -Fq 'length(B, H) = length(C, K) [symmetric] unused(M, N)' "$tmp/affine"
grep -Fq 'equivalent: length(B, M) = length(C, N)' "$tmp/affine"
reject <<'EOF'
show_equivalents=maybe
triangle(A,B,C)
EOF

# A proved base circle needs only three anchors, a line only two.
./geo-writer >"$tmp/incidence" <<EOF
rules=$tmp/minimal
points=0
show_equivalents=true
disable_coincidences=equal, angle, parallel, perpendicular
cyclic_quadrilateral(A,B,C,D)
M=midpoint(B,C)
P=reflect_line(C,perpendicular_line(B,line(B,C)))
X=intersect(line(A,M),circumcircle(A,B,C),A)
EOF
grep -qx '2 theorem groups' "$tmp/incidence"
grep -Fq 'cyclic(A, B, C, X) [symmetric] unused(D, P)' "$tmp/incidence"
grep -Fq 'equivalent: cyclic(B, C, D, X)' "$tmp/incidence"
grep -Fq 'collinear(B, C, P) [asymmetric] unused(A, D, M, X)' "$tmp/incidence"
grep -Fq 'equivalent: collinear(C, M, P)' "$tmp/incidence"
echo 'All tests passed'
