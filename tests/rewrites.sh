mkdir "$tmp/rewrites"
cat >"$tmp/diagram" <<GEO
simplifications=$tmp/rewrites
points=0
show_easy=true
triangle(A,B,C)
X=intersect(diameter(C,A),diameter(B,A),A)
GEO
./geo-writer "$tmp/diagram" >"$tmp/control"
grep -q '^X = circle_circle(' "$tmp/control"

# A well-typed but false rule must leave no helper or changed output.
cat >"$tmp/rewrites/local.rules" <<'RULE'
circle_circle(diameter(P,Q),diameter(P,R),P) -> foot(Q,line(P,R))
RULE
./geo-writer "$tmp/diagram" | cmp "$tmp/control" -

# Match swapped operands, introduce the missing line, and refuse the
# reverse rewrite. Both descriptions have depth one.
cat >>"$tmp/rewrites/local.rules" <<'RULE'
intersect(diameter(Top,Left), # shared endpoint
          diameter(Top,Right),Top)
    -> foot(Top,line(Left,Right))
foot(A,line(B,C)) -> circle_circle(diameter(A,B),diameter(A,C),A)
RULE
./geo-writer "$tmp/diagram" >"$tmp/out"
grep -Eq '^_[0-9]+ = line\((B, C|C, B)\)$' "$tmp/out"
grep -Eq '^X = foot\(A, line\((B, C|C, B)\)\)$' "$tmp/out"
if grep -q 'diameter(' "$tmp/out"; then exit 1; fi

for bad in 'foot(P,L) -> midpoint(P,Q)' 'line(A,B) -> midpoint(A,B)' \
           'foot(A,A) -> A' 'midpoint(A,B) -> typo(A,B)' 'line(A,B) ->'; do
    printf '%s\n' "$bad" >"$tmp/rewrites/local.rules"
    reject <"$tmp/diagram"
    grep -q 'local.rules:1:' "$tmp/out"
done
# Proof mode never loads presentation rules.
cat >"$tmp/input" <<EOF
simplifications=$tmp/rewrites
mode = proof
triangle(A,B,C)
M = midpoint(B,C)
N = midpoint(A,C)
prove parallel(M,N,A,B)
EOF
check_proofs "$tmp/input"

# A diameter tangent ties the perpendicular on depth and ancestor counts.
# Its replacement must also unlock the two-perpendicular antipode rule.
./geo-writer >"$tmp/tangent" <<'GEO'
disable_coincidences=tangent_line,tangent_circle
points=0
show_easy=true
triangle(A,P,C)
t=tangent(diameter(P,A),P)
X=intersect(t,line(A,C))
D=intersect(t,perpendicular_line(C,line(A,C)))
GEO
grep -Eq '^t = perpendicular_line\(P, line\((A, P|P, A)\)\)$' "$tmp/tangent"
grep -Eq '^D = antipode\(circumcircle\(A, P, C\), A\)$' "$tmp/tangent"
if grep -q 'diameter(' "$tmp/tangent"; then exit 1; fi
