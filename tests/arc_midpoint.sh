cat >"$tmp/input" <<'EOF'
mode=proof
triangle(A,B,C)
k=circumcircle(A,B,C)
O=circumcenter(A,B,C)
I=incenter(A,B,C)
J=excenter(A,B,C)
N=arc_midpoint(B,A,C)
M=opposite_arc_midpoint(B,A,C)
prove cyclic(A,B,C,N)
prove cyclic(A,B,C,M)
prove equal(N,B,N,C)
prove equal(M,B,M,C)
prove collinear(A,I,M)
prove collinear(A,J,M)
prove perpendicular(A,M,A,N)
prove perpendicular(A,I,A,N)
prove perpendicular(M,B,B,N)
prove perpendicular(M,N,B,C)
prove equal(M,B,M,I)
prove equal(M,B,M,J)
prove midpoint(O,M,N)
prove midpoint(M,I,J)
T=intersect(tangent(k,M),line(A,B))
prove parallel(M,T,B,C)
EOF
check_proofs "$tmp/input"

# Verify arc_midpoint and opposite_arc_midpoint pick the right arcs.
cat >"$tmp/input" <<'EOF'
mode=proof
triangle(A,B,C)
I=incenter(A,B,C)
N=arc_midpoint(B,A,C)
M=opposite_arc_midpoint(B,A,C)
prove collinear(A,I,N)
prove perpendicular(A,I,A,M)
EOF
./geo-writer "$tmp/input" >"$tmp/out"
test "$(grep -c 'NUMERICAL MISMATCH$' "$tmp/out")" = 2

# Operand symmetry in the first and third arguments, and antipode identity.
cat >"$tmp/input" <<'EOF'
mode=proof
triangle(A,B,C)
k=circumcircle(A,B,C)
O=circumcenter(A,B,C)
N1=arc_midpoint(B,A,C)
N2=arc_midpoint(C,A,B)
M1=opposite_arc_midpoint(B,A,C)
M2=opposite_arc_midpoint(C,A,B)
X=intersect(external_bisector(B,A,C),k,A)
Y=intersect(angle_bisector(B,A,C),k,A)
prove equal(N1,B,X,B)
prove equal(M1,B,Y,B)
prove midpoint(O,X,Y)
prove midpoint(O,N2,M2)
EOF
check_proofs "$tmp/input"

# Verify exact interning (alias collapse) for swapped arguments and intersections.
cat >"$tmp/input" <<'EOF'
mode=proof
triangle(A,B,C)
k=circumcircle(A,B,C)
N=arc_midpoint(B,A,C)
M=opposite_arc_midpoint(B,A,C)
prove collinear(N,arc_midpoint(C,A,B),A)
EOF
if ./geo-writer "$tmp/input" >"$tmp/out" 2>&1; then
    echo "Expected degenerate goal error for interned arc_midpoint(C,A,B)"
    exit 1
fi
grep -q 'degenerate goal' "$tmp/out"

# Simplifications on a non-original triangle (exercises centers.rules directly).
for case in \
    'X=intersect(external_bisector(D,A,C),k,A)|^X = arc_midpoint\((D, A, C|C, A, D)\)$' \
    'X=intersect(angle_bisector(D,A,C),k,A)|^X = opposite_arc_midpoint\((D, A, C|C, A, D)\)$' \
    'X=intersect(line(A,incenter(A,D,C)),k,A)|^X = opposite_arc_midpoint\((D, A, C|C, A, D)\)$' \
    'X=intersect(line(A,excenter(A,D,C)),k,A)|^X = opposite_arc_midpoint\((D, A, C|C, A, D)\)$' \
    'X=intersect(line(D,excenter(A,D,C)),k,D)|^X = arc_midpoint\((A, D, C|C, D, A)\)$' \
    'X=antipode(k,opposite_arc_midpoint(D,A,C))|^X = arc_midpoint\((D, A, C|C, A, D)\)$' \
    'X=antipode(k,arc_midpoint(D,A,C))|^X = opposite_arc_midpoint\((D, A, C|C, A, D)\)$'; do
    def=${case%%|*}
    pat=${case#*|}
    cat >"$tmp/input" <<EOF
points=0
show_easy=true
triangle(A,B,C)
D=midpoint(B,C)
k=circumcircle(A,D,C)
$def
EOF
    ./geo-writer "$tmp/input" >"$tmp/out"
    grep -Eq "$pat" "$tmp/out"
done

reject <<'EOF'
triangle(A,B,C)
N=arc_midpoint(B,B,C)
EOF
reject <<'EOF'
triangle(A,B,C)
M=opposite_arc_midpoint(A,B,A)
EOF

./geo-writer >"$tmp/out" <<'EOF'
only=arc_midpoint
points=1
show_easy=true
triangle(A,B,C)
EOF
grep -Eq '^_.* = arc_midpoint\([ABC], [ABC], [ABC]\)$' "$tmp/out"

./geo-writer >"$tmp/out" <<'EOF'
only=opposite_arc_midpoint
points=1
show_easy=true
triangle(A,B,C)
EOF
grep -Eq '^_.* = opposite_arc_midpoint\([ABC], [ABC], [ABC]\)$' "$tmp/out"
