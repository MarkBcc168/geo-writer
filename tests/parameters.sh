cat >"$tmp/ortho" <<'GEO'
triangle(A,B,C)
H = orthocenter(A,B,C)
E = point(line(A,C))
F = intersect(line(A,B),perpendicular_line(H,line(H,E)))
GEO
./geo-writer --symmetries <"$tmp/ortho" >"$tmp/swaps"
grep -qx 'B,C,E,F' "$tmp/swaps"
if grep -qx 'B,C' "$tmp/swaps"; then exit 1; fi
{ echo symmetry='(B,C),(E,F)'; echo points=25; echo trials=2; echo show_easy=true; cat "$tmp/ortho"; } |
    ./geo-writer >"$tmp/out"
grep -q '^E = point(line(A, C))' "$tmp/out"
grep -Fq '(line(H, E)) perp (line(H, F)) [symmetric]' "$tmp/out"

# Incidence alone passes here. The reverse mapping scales by 1/4.
reject <<'GEO'
symmetry=(B,C),(E,F)
triangle(A,B,C)
E=point(line(A,C))
D=intersect(line(A,B),parallel_line(E,line(B,C)))
F=midpoint(A,D)
GEO
grep -q 'not an involution' "$tmp/out"
reject <<'GEO'
triangle(A,B,C)
X=point(A)
GEO
cat >"$tmp/cyclic" <<'GEO'
A=point()
B=point()
C=point()
D=point(circumcircle(A,B,C))
GEO
test "$(./geo-writer --symmetries <"$tmp/cyclic" | wc -l)" -eq 9
test "$(head -2 "$tmp/ortho" | ./geo-writer --symmetries | wc -l)" -eq 9
{ echo mode=proof; cat "$tmp/cyclic"; cat <<'GEO'
E=point(line(B,C))
prove cyclic(A,B,C,D)
prove collinear(B,C,E)
GEO
} >"$tmp/params"
check_proofs "$tmp/params"

# Intern by variable identity, not by construction and parents.
./geo-writer >"$tmp/out" <<'GEO'
trials=3
points=0
show_easy=true
triangle(A,B,C)
E=point(line(A,B))
F=point(line(A,B))
GEO
grep -q '^collinear(A, B, E, F)' "$tmp/out"
test "$(grep -c '= point(' "$tmp/out")" -eq 2

# Generalized scoring counts only parameters used by the goal.
./geo-writer >"$tmp/out" <<'GEO'
points=0
show_easy=true
triangle(A,B,C)
D=point(circumcircle(A,B,C))
X=point()
GEO
grep -Eq '^cyclic\(A, B, C, D\).*bash\(3\)$' "$tmp/out"

# Seed 1972 puts the first intersection too far away in one sample.
cat >"$tmp/resample" <<'GEO'
seed=1972
points=0
show_easy=true
triangle(A,B,C)
E=point(line(A,C))
F=intersect(line(A,B),perpendicular_line(C,line(B,E)))
GEO
./geo-writer "$tmp/resample" >"$tmp/out"
grep -q '^collinear(A, B, F)' "$tmp/out"
./geo-writer "$tmp/resample" >"$tmp/repeated"
cmp "$tmp/out" "$tmp/repeated"

# An impossible construction must still fail at the original file line.
reject <<'GEO'
points=0
triangle(A,B,C)

E=point(line(A,C))
F=circumcenter(A,C,E)
GEO
grep -q 'invalid or degenerate construction on line 5$' "$tmp/out"
