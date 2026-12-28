cat >"$tmp/base" <<'EOF'
triangle(A, B, C)
M = midpoint(B,C)
p = perpendicular_bisector(A,M)
E = intersect(p, line(A,C))
F = intersect(p, line(A,B))
EOF
{ echo 'points = 0'; echo 'show_easy = true'; echo 'scope = used'; cat "$tmp/base"; } |
    ./geo-writer >"$tmp/out"
grep -Fq 'collinear(A, C, E) [asymmetric] unused(B, F)  |  num_points(5) [proved]' "$tmp/out"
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
./geo-writer "$tmp/run.geo" >"$tmp/a" 2>"$tmp/progress"
grep -Fxq 'Trial 1/2 (seed 31)' "$tmp/progress"
grep -Fxq 'Trial 2/2 (seed 32)' "$tmp/progress"
./geo-writer <"$tmp/run.geo" >"$tmp/b"
cmp "$tmp/a" "$tmp/b"
test "$(grep -Ec 'theorem groups?$' "$tmp/a")" = 1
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
# Parse large counts without actually scheduling a million trials.
printf 'points=10001\ntrials=1000001\ntriangle(A,B,C)\n' |
    ./geo-writer --symmetries | grep -qx 'B,C'
for bad in 'seed = -1' 'points = 1.5' 'points = -1' 'trials = 0' 'trials = 1.5' 'mode = unknown' 'show_easy = maybe' 'disable = blah' 'typo = 5'; do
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

# Depth settings apply to random selection, independently of proof scoring.
for bad in 0 -1 nan inf 2x; do
    printf 'depth_penalty=%s\ntriangle(A,B,C)\n' "$bad" | reject
done
for c in 1 2 2.5 3; do
    printf 'depth_penalty=%s\nonly=midpoint\npoints=6\nshow_easy=true\ntriangle(A,B,C)\n' "$c" |
        ./geo-writer >"$tmp/c$c"
done
printf 'only=midpoint\npoints=6\nshow_easy=true\ntriangle(A,B,C)\n' |
    ./geo-writer | cmp "$tmp/c3" -

# An ordered construction distinguishes all three simultaneous swaps.
for base in quadrilateral cyclic_quadrilateral; do
    for pair in 'A,B,C,D' 'A,C,B,D' '(A,D),(B,C)'; do
        case "$pair" in
            A,B*) expected='B, D' ;;
            A,C*) expected='C, A' ;;
            *) expected='D, B' ;;
        esac
        printf 'symmetry=%s\npoints=0\nshow_easy=true\n%s(A,B,C,D)\nX=reflect_point(A,C)\n' "$pair" "$base" |
            ./geo-writer >"$tmp/double"
        grep -Fq "= reflect_point($expected)" "$tmp/double"
    done
done
for base in triangle_side quadrilateral; do
    printf 'symmetry=A,B,B,D\n%s(A,B,C,D)\n' "$base" | reject
done
printf 'symmetry=A,B,C,D\ntriangle_side(A,B,C,D)\n' | reject
