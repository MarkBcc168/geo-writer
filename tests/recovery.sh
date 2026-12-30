# Both reported configurations must close in either proof scope, and
# should disappear from the default generator report.
check_recovered() {
    for scope in all used; do
        { echo "scope=$scope"; cat "$tmp/case"; } >"$tmp/input"
        check_proofs "$tmp/input"
        { echo "scope=$scope"; echo points=0; sed '/^mode=/d; /^prove /d' "$tmp/case"; } |
            ./geo-writer >"$tmp/report"
        grep -qx '0 theorem groups' "$tmp/report"
    done
}

# Altitude endpoints differ from the displayed representatives.
cat >"$tmp/case" <<'GEO'
mode=proof
triangle(A, B, C)
O = circumcenter(A, B, C)
_4 = line(A, C)
E = point(_4)
_6 = line(O, E)
_7 = perpendicular_line(O, _6)
_8 = line(A, B)
F = intersect(_7, _8)
_22 = perpendicular_line(F, _4)
_23 = perpendicular_line(E, _8)
_2577 = intersect(_22, _23)
prove perpendicular(A,_2577,E,F)
prove perpendicular(F,_2577,A,E)
prove perpendicular(E,_2577,A,F)
GEO
check_recovered
grep -Fq 'orthocenter.converse' "$tmp/out"

# Each center is recovered from a chord bisector and a tangent normal.
cat >"$tmp/case" <<'GEO'
mode=proof
triangle(A, B, C)
O = circumcenter(A, B, C)
_4 = line(A, C)
E = point(_4)
_6 = line(O, E)
_7 = perpendicular_line(O, _6)
_8 = line(A, B)
F = intersect(_7, _8)
_151 = circumcircle(A, E, B)
_152 = circumcircle(A, F, C)
_172 = circle_circle(_151, _152, A)
_189 = perpendicular_bisector(F, A)
_190 = perpendicular_bisector(E, A)
_822 = tangent(_151, B)
_823 = tangent(_152, C)
_1965 = perpendicular_line(B, _822)
_1966 = perpendicular_line(C, _823)
_1973 = intersect(_190, _1965)
_1974 = intersect(_189, _1966)
prove perpendicular(A,_172,_1973,_1974)
prove equal(_1973,A,_1973,B)
prove equal(_1973,A,_1973,E)
GEO
check_recovered
grep -Fq 'center(_1973, _151)' "$tmp/out"
grep -Fq 'center(_1974, _152)' "$tmp/out"

# Neither X nor Y represents the line AB.
cat >"$tmp/case" <<'GEO'
mode=proof
triangle(A,B,C)
X=point(line(A,B))
Y=point(line(A,B))
H=intersect(perpendicular_line(Y,line(C,X)),perpendicular_line(C,line(A,B)))
prove perpendicular(X,H,Y,C)
GEO
check_proofs "$tmp/case"
grep -Fq 'orthocenter.converse' "$tmp/out"

# Hidden endpoints also matter to parallelogram rules.
cat >"$tmp/case" <<'GEO'
mode=proof
triangle(A,B,C)
X=point(line(A,B))
Y=point(line(A,C))
D=intersect(parallel_line(X,line(A,C)),parallel_line(Y,line(A,B)))
M=midpoint(A,D)
prove midpoint(M,X,Y)
GEO
check_proofs "$tmp/case"
grep -Fq 'parallelogram.sides' "$tmp/out"

# Two tangent normals and a new slider.
cat >"$tmp/case" <<'GEO'
mode=proof
triangle(A,B,C)
k=circumcircle(A,B,C)
u=perpendicular_line(A,tangent(k,A))
v=perpendicular_line(B,tangent(k,B))
O=intersect(u,v)
X=point(k)
prove equal(O,A,O,X)
prove equal(O,C,O,B)
GEO
check_proofs "$tmp/case"
grep -Fq 'unique intersection of center lines' "$tmp/out"

# Disjoint chords and an indirectly known fourth member.
cat >"$tmp/case" <<'GEO'
mode=proof
cyclic_quadrilateral(A,B,C,D)
k=circumcircle(A,B,C)
O=intersect(perpendicular_bisector(A,B),perpendicular_bisector(C,D))
X=point(k)
prove equal(O,A,O,X)
GEO
check_proofs "$tmp/case"
grep -Fq 'unique intersection of center lines' "$tmp/out"

# A normal and a chord involving a recovered member.
cat >"$tmp/case" <<'GEO'
mode=proof
cyclic_quadrilateral(A,B,C,D)
k=circumcircle(A,B,C)
l=perpendicular_line(A,tangent(k,A))
O=intersect(l,perpendicular_bisector(B,D))
prove equal(O,A,O,D)
GEO
check_proofs "$tmp/case"
grep -Fq 'circle.recover_member' "$tmp/out"

# Combine a diameter with a tangent normal.
cat >"$tmp/case" <<'GEO'
mode=proof
triangle(A,B,C)
k=circumcircle(A,B,C)
D=antipode(k,A)
O=intersect(line(A,D),perpendicular_line(B,tangent(k,B)))
prove midpoint(O,A,D)
prove equal(O,A,O,C)
GEO
check_proofs "$tmp/case"

# With reflection rules disabled the point still numerically matches the
# center. The normal at A and diameter AD are the SAME constraint.
mkdir "$tmp/one-axis"
grep -E '^circle\.(radii|diameter_tangent) ' rules/circles.rules >"$tmp/one-axis/test.rules"
./geo-writer >"$tmp/out" <<GEO
mode=proof
rules=$tmp/one-axis
triangle(A,B,C)
k=circumcircle(A,B,C)
D=antipode(k,A)
O=intersect(perpendicular_line(A,tangent(k,A)),perpendicular_bisector(B,C))
prove collinear(A,D,O)
prove equal(O,A,O,B)
GEO
grep -Fq 'collinear(A, D, O) PROVED' "$tmp/out"
grep -Fq 'equal(O, A, O, B) NOT PROVED' "$tmp/out"

# Regressions from generated diagrams. Replay as proofs, then ensure
# proved groups are hidden even with angle and cyclic output disabled.
check_gap() {
    for scope in used all; do
        { echo "scope=$scope"; cat "$tmp/gap"; } >"$tmp/input"
        check_proofs "$tmp/input"
        { echo "scope=$scope"; echo points=0
          echo disable_coincidences=angle,cyclic
          sed '/^mode=/d; /^prove /d' "$tmp/gap"
        } | ./geo-writer >"$tmp/replay"
        grep -qx '0 theorem groups' "$tmp/replay"
    done
}

cat >"$tmp/gap" <<'GEO'
mode=proof
triangle(A,B,C)
H=orthocenter(A,B,C)
_4=line(A,C)
E=point(_4)
_6=line(E,H)
_7=perpendicular_line(H,_6)
_8=line(A,B)
F=intersect(_7,_8)
_148=circumcircle(F,H,B)
_149=circumcircle(E,H,C)
_302=circumcircle(B,C,A)
_389=tangent(_149,C)
_390=tangent(_148,B)
_408=line_circle(_389,_302,C)
_409=line_circle(_390,_302,B)
prove equal(A,H,_408,_409)
GEO
check_gap
grep -Fq "sine rule with shared chord" "$tmp/out"

cat >"$tmp/gap" <<'GEO'
mode=proof
triangle(A,B,C)
H=orthocenter(A,B,C)
_4=line(A,C)
E=point(_4)
_6=line(E,H)
_7=perpendicular_line(H,_6)
_8=line(A,B)
F=intersect(_7,_8)
_10=circumcircle(A,B,E)
_11=circumcircle(A,C,F)
_721=perpendicular_bisector(B,F)
_722=perpendicular_bisector(C,E)
_723=intersect(_721,_722)
_734=circle_circle(_10,_11,A)
prove perpendicular(A,_734,_723,_734)
GEO
check_gap
grep -Fq "spiral.midpoint_axes" "$tmp/out"

cat >"$tmp/gap" <<'GEO'
mode=proof
triangle(A,B,C)
H=orthocenter(A,B,C)
_4=line(A,C)
E=point(_4)
_6=line(E,H)
_7=perpendicular_line(H,_6)
_8=line(A,B)
F=intersect(_7,_8)
_272=midpoint(E,F)
_376=parallel_line(F,_4)
_377=parallel_line(E,_8)
_1517=intersect(_376,_377)
prove equal(A,_272,_272,_1517)
prove midpoint(_272,A,_1517)
prove parallel(A,E,F,_1517)
prove parallel(A,F,E,_1517)
GEO
check_gap
grep -Fq "parallelogram.midpoint" "$tmp/out"

cat >"$tmp/gap" <<'GEO'
mode=proof
triangle(A,B,C)
P=point()
_196=circumcircle(B,P,C)
_229=circle(A,C)
_230=circle(A,B)
_254=circle_circle(_196,_229,C)
_255=circle_circle(_196,_230,B)
_266=circumcircle(A,B,_255)
_267=circumcircle(A,C,_254)
prove tangent_circle(_266,_267)
prove angle(B,A,C,_254,A,_255)
prove parallel(B,_255,C,_254)
GEO
check_gap
grep -Fq "circle.chord_axes" "$tmp/out"

# Neither the orthocenter nor the perpendicular sliders are needed
# for the intersecting chords lemma.
cat >"$tmp/input" <<'GEO'
mode=proof
triangle(P,A,C)
B=point(line(A,P))
D=point(line(P,C))
X=circle_circle(circumcircle(C,P,A),circumcircle(D,B,P),P)
O=intersect(perpendicular_bisector(D,C),perpendicular_bisector(A,B))
prove perpendicular(X,P,X,O)
GEO
check_proofs "$tmp/input"

# At the common center arbitrary chords need not be parallel.
./geo-writer >"$tmp/out" <<'GEO'
mode=proof
cyclic_quadrilateral(A,B,C,D)
O=circumcenter(A,B,C)
prove parallel(A,B,C,D)
GEO
grep -q 'NUMERICAL MISMATCH' "$tmp/out"

# Generic triangle, seeds 8 and 21 with eight additional points.
cat >"$tmp/symmedian" <<'GEO'
mode=proof
triangle(A,B,C)
X=reflect_point(B,C)
T=intersect(tangent(circumcircle(A,B,C),C),perp_bisector(A,X))
k=circumcircle(A,C,X)
prove tangent_line(line(A,T),k)
prove tangent_line(line(X,T),k)
prove angle(A,C,B,A,X,T)
GEO
check_proofs "$tmp/symmedian"
cat >"$tmp/altitudes" <<'GEO'
mode=proof
triangle(A,B,C)
F=foot(C,line(A,B))
H=orthocenter(A,B,C)
X=reflect_point(F,B)
M=midpoint(A,F)
prove perpendicular(C,M,H,X)
prove perpendicular(C,X,H,M)
GEO
check_proofs "$tmp/altitudes"
check_proofs examples/unproved/orthocenter.geo
