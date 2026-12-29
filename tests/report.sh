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
    asymmetric = /\[asymmetric\]/
    marked = /\[90 degrees\]|\[isosceles trapezoid\]|\[two right angles\]/
    if ($0 !~ /unused\(/) $0 = ""
    sub(/^.*unused\(/, "")
    sub(/\).*/, "")
    count = length($0) ? split($0, points, ",") : 0
    rank = 100 * asymmetric + 2 * count + marked
    if (rank < previous) exit 1
    previous = rank
    seen[asymmetric] = 1
    counts[count] = 1
}
END {
    for (n in counts) distinct++
    if (!(0 in seen) || !(1 in seen) || distinct < 3) exit 1
}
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
disable_coincidences=angle,cyclic,parallel,perpendicular,collinear,tangent_line,tangent_circle
triangle(A,B,C)
D=trapezoid(A,B,C)
E=trapezoid(A,C,B)
H=orthocenter(A,E,B)
K=orthocenter(A,D,C)
M=midpoint(H,B)
N=midpoint(K,C)
EOF
grep -qx '1 theorem group' "$tmp/affine"
grep -Fq 'length(B, H) = length(C, K) [symmetric] unused(M, N)' "$tmp/affine"
grep -Fq 'equivalent: length(B, M) = length(C, N)' "$tmp/affine"
reject <<'EOF'
show_equivalents=maybe
triangle(A,B,C)
EOF

# A proved base circle needs three anchors. Cleanup turns P into a point
# reflection, so the midpoint rule now proves the whole line.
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
grep -qx '1 theorem group' "$tmp/incidence"
grep -Fq 'cyclic(A, B, C, X) [symmetric] unused(D, P)' "$tmp/incidence"
grep -Fq 'equivalent: cyclic(B, C, D, X)' "$tmp/incidence"

# A projection on AB, an original orthocenter and affine operations.
cat >"$tmp/bash" <<'GEO'
disable_coincidences=tangent_line,tangent_circle
show_easy=true
points=0
triangle(A,B,C)
D=intersect(line(A,B),diameter(A,C),A)
H=orthocenter(A,B,C)
P=reflect_point(B,H)
Q=antipode(circle(A,C),C)
GEO
./geo-writer "$tmp/bash" >"$tmp/default"
# Cleanup now exposes a foot and the prover settles the diagram.
grep -q '^D = foot(C, line(A, B))$' "$tmp/default"
grep -q '^angle.*bash(3)$' "$tmp/default"
grep -q ' perp .*bash(1)$' "$tmp/default"
{ echo sort_by_bash_score=true; cat "$tmp/bash"; } | ./geo-writer >"$tmp/sorted"
# Within the symmetric class with D,P,Q unused the larger score wins.
grep -F '[symmetric] unused(D, P, Q)' "$tmp/sorted" | sed 's/.*bash(//;s/)//' >"$tmp/scores"
printf '3\n1\n' | cmp "$tmp/scores" -
{ echo minimum_bash_score=3; echo show_bash_score=false; cat "$tmp/bash"; } |
    ./geo-writer >"$tmp/filtered"
grep 'bash(3)$' "$tmp/default" | sed 's/  bash(3)$//' >"$tmp/expected"
grep -F 'num_points(' "$tmp/filtered" | cmp "$tmp/expected" -
if grep -Eq 'bash\(| perp ' "$tmp/filtered"; then exit 1; fi

# The representative replay above also compares scores with alternatives hidden.
grep -q 'bash(8)$' "$tmp/compact"
grep -q 'bash(16)$' "$tmp/compact"
for bad in 'minimum_bash_score=-1' 'show_bash_score=no' 'sort_by_bash_score=1'; do
    printf '%s\n' "$bad" 'triangle(A,B,C)' | reject
done

# A helpful circle may be absent, already named, or defined after D.
for where in before after absent; do
    {
        echo points=0
        echo show_easy=true
        echo 'triangle(A,B,C)'
        echo 'M=midpoint(A,B)'
        if [ "$where" = before ]; then echo 'k=circumcircle(A,B,C)'; fi
        echo 'D=intersect(perpendicular_line(B,line(M,B)),perpendicular_line(C,line(A,C)))'
        if [ "$where" = after ]; then echo 'k=circumcircle(A,B,C)'; fi
    } | ./geo-writer >"$tmp/clean"
    grep -Eq '^D = antipode\((k|circumcircle\(A, B, C\)), A\)$' "$tmp/clean"
    if [ "$where" != absent ]; then grep -Fxq 'D = antipode(k, A)' "$tmp/clean"; fi
    grep -Eq '^cyclic\(A, B, C, D\).*unused\(M\)  [|]  num_points\(4\)' "$tmp/clean"
    # A generalized D can still move on one perpendicular. Cleanup must
    # remove the helpers from the actual construction definitions.
    if grep -Eq '^[^ ]+ = .*perpendicular_line|unused\(\)' "$tmp/clean"; then exit 1; fi
done
{ echo sort_by_bash_score=false; cat "$tmp/bash"; } | ./geo-writer >"$tmp/unsorted"
cmp "$tmp/default" "$tmp/sorted"
if grep -Fq 'unused()' "$tmp/default"; then exit 1; fi

# Even with the diameter rule disabled, promote the circle over its angles.
./geo-writer >"$tmp/quad" <<GEO
points=0
rules=$tmp/minimal
show_equivalents=true
triangle(A,B,C)
D=antipode(A,circle(A,B,C))
GEO
grep -q '^cyclic(A, B, C, D)' "$tmp/quad"
grep -q '^  equivalent: angle(' "$tmp/quad"
if grep -q '^  equivalent: cyclic(' "$tmp/quad"; then exit 1; fi
# Prefer collinear statements over equivalent cyclic quadrilaterals.
./geo-writer >"$tmp/col_pref" <<EOF
rules=$tmp/minimal
points=0
show_equivalents=true
disable_coincidences=equal, angle, parallel, perpendicular
triangle(A,B,C)
P=intersect(perpendicular_bisector(B,C),angle_bisector(B,A,C))
X=foot(P,line(B,C))
Y=foot(P,line(A,C))
Z=foot(P,line(A,B))
EOF
grep -qx '1 theorem group' "$tmp/col_pref"
grep -Fq 'collinear(X, Y, Z)' "$tmp/col_pref"
grep -Fq 'equivalent: cyclic(' "$tmp/col_pref"

# Prefer parallel/perpendicular directions over equivalent equal angles.
./geo-writer >"$tmp/dir_pref" <<EOF
rules=$tmp/minimal
points=0
show_equivalents=true
disable_coincidences=equal, cyclic, collinear
triangle(A,B,C)
H=trapezoid(A,B,C)
Q=reflect_line(C,line(A,B))
EOF
# Without direction priority the shorter angle statement wins. Check
# that it appears under the parallel claim, regardless of other groups.
awk '
/^[^ ]/ { direction = index($0, "(line(A, Q) || line(B, H)) ") == 1 }
direction && $0 == "  equivalent: angle(B, A, C) = angle(Q, A, B)" { found = 1 }
END { exit !found }
' "$tmp/dir_pref"

# Default sort is descending even if score display is disabled.
{ echo show_bash_score=false; cat "$tmp/bash"; } | ./geo-writer >"$tmp/hidden"
sed 's/  bash([0-9]*)$//' "$tmp/default" | cmp "$tmp/hidden" -

# Classify four-point angle claims even when cyclic and direction
# representatives are disabled.
for shape in trapezoid parallelogram; do
    ./geo-writer >"$tmp/shape" <<GEO
points=0
show_easy=true
disable_coincidences=equal,cyclic,parallel,perpendicular,collinear
triangle(A,B,C)
D=$shape(A,B,C)
GEO
    marker=$shape
    if [ "$shape" = trapezoid ]; then marker='isosceles trapezoid'; fi
    grep '^angle(' "$tmp/shape" | grep -Fq "[$marker]"
done
