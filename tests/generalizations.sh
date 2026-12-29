# The two incidences at an intersection support different statements.
# Keeping just one of them cannot preserve the angle identity.
cat >"$tmp/cross" <<'GEO'
points=0
show_easy=true
triangle(A,B,C)
a=line(A,B)
b=perpendicular_bisector(B,C)
P=intersect(a,b)
M=midpoint(P,C)
GEO
./geo-writer "$tmp/cross" >"$tmp/out"
grep '^collinear(A, B, P)' "$tmp/out" | grep -Fq '[generalization A: P = point(a)]'
grep '^length(B, P)' "$tmp/out" | grep -Fq '[generalization A: P = point(b)]'
grep '^collinear(C, P, M)' "$tmp/out" | grep -Fq '[generalization A: P = point()]'
if grep '^angle' "$tmp/out" | grep -q 'generalization'; then exit 1; fi
{ echo filter_generalizations_a=true; cat "$tmp/cross"; } | ./geo-writer >"$tmp/filtered"
grep -q '^angle' "$tmp/filtered"
if grep -q 'generalization' "$tmp/filtered"; then exit 1; fi

# Search for a circle without declaring one or even detecting cyclic claims.
# Concyclicity survives, but an antipode's right angles need the exact point.
cat >"$tmp/antipodal" <<'GEO'
points=0
show_easy=true
triangle(A,B,C)
P=reflect_point(A,circumcenter(A,B,C))
GEO
./geo-writer "$tmp/antipodal" >"$tmp/out"
grep '^cyclic(A, B, C, P)' "$tmp/out" | grep -Fq 'P = point(circumcircle(A, B, C))'
if grep '^angle.*\[90 degrees\]' "$tmp/out" | grep -q 'P = point('; then exit 1; fi
{ echo disable_coincidences=cyclic; cat "$tmp/antipodal"; } |
    ./geo-writer | grep '^angle' | grep -Fq 'P = point(circumcircle(A, B, C))'

# Neither a slider's current constraint nor a locus defined via its own
# descendants gives it any more freedom. Check the entire grouped claim.
./geo-writer >"$tmp/out" <<'GEO'
points=0
show_easy=true
triangle(A,B,C)
P=point(line(A,B))
M=midpoint(P,C)
N=midpoint(P,M)
GEO
grep '^collinear(A, B, P)' "$tmp/out" | grep -qv 'generalization'
grep '^collinear(C, P, M, N)' "$tmp/out" | grep -Fq 'P = point()'
if grep -Fq 'M = point(line(C, N))' "$tmp/out"; then exit 1; fi

# With a single generator every added midpoint admits type B. The two
# switches are independent, even when a trial contains both types.
cat >"$tmp/both" <<'GEO'
points=1
only=midpoint
disable_coincidences=tangent_line,tangent_circle
show_easy=true
triangle(A,B,C)
M=midpoint(A,B)
GEO
for type in a b; do
    { echo "filter_generalizations_$type=true"; cat "$tmp/both"; } | ./geo-writer >"$tmp/$type"
done
grep -Fq '[generalization B: _' "$tmp/a"
grep -Fq '[generalization A: M = point(line(A, B))]' "$tmp/b"
if grep -Fq '[generalization A:' "$tmp/a" || grep -Fq '[generalization B:' "$tmp/b"; then exit 1; fi
{ echo filter_generalizations_a=true; echo filter_generalizations_b=true; cat "$tmp/both"; } |
    ./geo-writer | grep -qx '0 theorem groups'
for type in a b; do
    printf 'filter_generalizations_%s=maybe\ntriangle(A,B,C)\n' "$type" | reject
done
