# Isolate the diameter rule so neither angle can follow from cyclicity.
mkdir "$tmp/diameter"
grep '^circle.diameter ' rules/circles.rules >"$tmp/diameter/only.rules"
cat >"$tmp/input" <<EOF
mode=proof
rules=$tmp/diameter
triangle(A,B,C)
k=circumcircle(A,B,C)
D=antipode(k,A)
prove perpendicular(A,B,B,D)
prove perpendicular(A,C,C,D)
EOF
check_proofs "$tmp/input"
grep -Fq 'right(A, B, D)' "$tmp/out"
grep -Fq 'right(A, C, D)' "$tmp/out"

cat >"$tmp/input" <<'EOF'
mode=proof
triangle(A,B,C)
k=circumcircle(A,B,C)
D=antipode(A,k)
O=circumcenter(C,B,A)
X=antipode(k,D)
prove midpoint(O,X,D)
prove cyclic(A,B,C,D)
prove perpendicular(A,B,B,D)
prove perpendicular(A,C,C,D)
EOF
check_proofs "$tmp/input"
reject <<'EOF'
triangle(A,B,C)
D=antipode(circle(A,B),C)
EOF

./geo-writer >"$tmp/out" <<'EOF'
only=antipode
points=1
show_easy=true
triangle(A,B,C)
k=circumcircle(A,B,C)
EOF
grep -Eq '^_.* = antipode\(k, [ABC]\)' "$tmp/out"
