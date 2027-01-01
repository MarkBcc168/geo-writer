# Test known and hidden contact, including a common tangent and a
# circumcircle that is absent from the input.
cat >"$tmp/A" <<'GEO'
triangle(A,B,C)
U = reflect_point(B,A)
l = perpendicular_line(A,line(A,B))
w = circle(B,A)
v = diameter(A,B)
u = circle(U,A)
GEO
cat >"$tmp/B" <<'GEO'
triangle(A,B,C)
l = line(B,C)
w = incircle(A,B,C)
GEO
cat >"$tmp/C" <<'GEO'
triangle(A,B,C)
M = midpoint(A,reflect_line(B,line(A,C)))
N = midpoint(B,reflect_line(A,line(B,C)))
w = circle(A,M)
v = circle(B,N)
GEO
cat >"$tmp/D" <<'GEO'
triangle(A,B,C)
U = reflect_point(B,A)
V = reflect_point(A,U)
w = circle(A,V)
v = circle(B,A)
GEO
cat >"$tmp/E" <<'GEO'
triangle(A,B,C)
O = circumcenter(A,B,C)
D = reflect_point(reflect_point(O,A),O)
E = reflect_point(O,midpoint(D,B))
w = circle(D,E)
a = perpendicular_line(A,line(A,O))
T = intersect(a,line(B,C))
S = reflect_point(T,O)
l = parallel_line(S,a)
GEO
for case in A B C D E; do
    for seed in 1 73 408; do
        { echo points=0; echo seed=$seed; echo show_easy=true; echo show_equivalents=true; cat "$tmp/$case"; } |
            ./geo-writer >"$tmp/result"
        case $case in
            A)
                test "$(grep -c '^tangent_' "$tmp/result")" = 1
                test "$(grep -c '^  equivalent: tangent_' "$tmp/result")" = 5
                test "$(grep -c 'tangent_line(l, ' "$tmp/result")" = 3
                grep -Fq 'tangent_circle(w, v) [internally tangent]' "$tmp/result"
                grep -Fq 'tangent_circle(w, u) [externally tangent]' "$tmp/result"
                grep -Fq 'tangent_circle(v, u) [externally tangent]' "$tmp/result";;
            B) grep -q '^tangent_line(l, w).*\[proved\]' "$tmp/result";;
            C) grep -Fq 'tangent_circle(w, v) [externally tangent]' "$tmp/result";;
            D) grep -Fq 'tangent_circle(w, v) [internally tangent]' "$tmp/result";;
            E)
                w=$(sed -n 's/^\([^ ]*\) = circumcircle(A, B, C)$/\1/p' "$tmp/result")
                test -n "$w"
                grep -Fq "tangent_line(l, $w)" "$tmp/result"
                grep -Fq "tangent_line(a, $w)" "$tmp/result"
                grep -Fq 'tangent_line(l, w)' "$tmp/result"
                grep -Fq "tangent_circle(w, $w) [externally tangent]" "$tmp/result";;
        esac
    done
done

{ echo mode=proof; echo scope=used; cat "$tmp/A"; echo 'prove tangent_line(l,w)'; echo 'prove tangent_circle(w,v)'; } >"$tmp/input"
check_proofs "$tmp/input"
{ echo mode=proof; cat "$tmp/B"; echo 'prove tangent_line(line(A,midpoint(B,C)),w)'; } |
    ./geo-writer | grep -q 'NUMERICAL MISMATCH'
reject <<'GEO'
mode=proof
triangle(A,B,C)
prove tangent_line(A,circle(B,A))
GEO
reject <<'GEO'
mode=proof
triangle(A,B,C)
prove tangent_circle(circle(A,B),circle(A,B))
GEO
reject <<'GEO'
tangencies=unknown
triangle(A,B,C)
GEO
# Every parameter is distinct even with the same parent.
{ echo points=0; echo show_easy=true; echo trials=2; echo tangencies=explicit; cat <<'GEO'
A=point()
B=point()
w=circle(A,B)
P=point(w)
Q=point(w)
l=tangent(w,P)
m=tangent(w,Q)
GEO
} | ./geo-writer >"$tmp/two"
test "$(grep -c '^tangent_line(' "$tmp/two")" = 2

# Infer the center from a tangent normal and a diameter, then reuse its
# proof to establish a different tangent. A secant must be rejected.
cat >"$tmp/contact-center" <<'GEO'
mode=proof
triangle(A,B,C)
k=circumcircle(A,B,C)
D=antipode(k,A)
O=intersect(line(A,D),perpendicular_line(B,tangent(k,B)))
t=perpendicular_line(C,line(O,C))
prove tangent_line(t,k)
GEO
check_proofs "$tmp/contact-center"
grep -Fq 'center(O, k)' "$tmp/out"
{ cat "$tmp/contact-center"; echo 'prove tangent_line(line(A,D),k)'; } |
    ./geo-writer | grep -q 'NUMERICAL MISMATCH'

# Isolate the alternate segment fallback. O is known, but the only
# provable tangent direction uses D, which is not a defining vertex.
# Ask for the consequence first to test inference independently of goal order.
mkdir "$tmp/tangent-rules"
cat >"$tmp/tangent-rules/min.rules" <<'GEO'
reflection.direction mirror XYL on PL -> ang PX PY -L -L
circle.tangent tangent LJA center OJ -> ang OA -L -90
GEO
cat >"$tmp/contact" <<GEO
mode=proof
rules=$tmp/tangent-rules
triangle(A,B,C)
k=circumcircle(A,B,C)
O=circumcenter(A,B,C)
D=point(k)
Q=point(parallel_line(A,line(B,D)))
R=reflect_line(Q,angle_bisector(B,A,D))
l=line(A,R)
prove perpendicular(A,R,A,O)
prove tangent_line(l,k)
GEO
check_proofs "$tmp/contact"
grep -Fq "circle.tangent" "$tmp/out"
cat >"$tmp/contact" <<GEO
mode=proof
rules=$tmp/tangent-rules
triangle(A,B,C)
k=circumcircle(A,B,C)
O=circumcenter(A,B,C)
D=point(k)
Q=point(perpendicular_line(A,line(B,D)))
X=reflect_line(Q,angle_bisector(B,A,D))
v=circle(X,A)
prove collinear(A,O,X)
prove tangent_circle(v,k)
GEO
check_proofs "$tmp/contact"
grep -Fq "common tangent at A" "$tmp/out"

# Unmarked numerical contact still provides no proof.
{ echo mode=proof; cat "$tmp/C"; echo 'prove tangent_circle(w,v)'; } |
    ./geo-writer | grep -Fq 'tangent_circle(w, v) NOT PROVED'
reject <<'GEO'
mixed_circles=-1
triangle(A,B,C)
GEO

# Separate witnesses for the two secants and parallel chords, both ways.
cat >"$tmp/chords" <<'GEO'
mode=proof
triangle(P,A,C)
B=point(line(P,A))
D=intersect(line(P,C),parallel_line(B,line(A,C)))
w=circumcircle(P,A,C)
v=circumcircle(D,P,B)
prove tangent_circle(v,w)
GEO
check_proofs "$tmp/chords"
grep -q 'parallel chords give tangency' "$tmp/out"
cat >"$tmp/chords" <<'GEO'
mode=proof
bound=1
triangle(P,A,C)
O=circumcenter(P,A,C)
U=point(line(P,O))
w=circumcircle(P,A,C)
v=circle(U,P)
B=line_circle(line(P,A),v,P)
D=line_circle(line(P,C),v,P)
prove parallel(D,B,C,A)
prove tangent_circle(w,v)
GEO
check_proofs "$tmp/chords"
grep -q 'tangent circles cut parallel chords' "$tmp/out"

cat >"$tmp/incidences" <<'GEO'
mode=proof
triangle(A,B,C)
M=midpoint(A,B)
l=perp_bisector(A,B)
w=diameter(A,M)
v=diameter(B,M)
prove tangent_line(l,w)
prove tangent_line(l,v)
prove tangent_line(line(A,M),incircle(A,B,C))
GEO
check_proofs "$tmp/incidences"

cat >"$tmp/crossing-contact" <<'GEO'
mode=proof
scope=used
triangle(A,B,C)
D=point(parallel_line(B,line(A,C)))
P=intersect(line(A,B),line(C,D))
prove tangent_circle(circumcircle(P,A,C),circumcircle(P,B,D))
GEO
check_proofs "$tmp/crossing-contact"

# The axis of (IBC) is available even without its center.
cat >"$tmp/axis" <<'GEO'
mode=proof
scope=used
triangle(A,B,C)
I=incenter(A,B,C)
H=orthocenter(A,B,C)
BA=line(B,A)
k=circumcircle(I,B,C)
v=circle(A,C)
w=circle(A,B)
F=foot(C,BA)
u=circumcircle(A,H,F)
P=circle_circle(v,k,C)
Q=circle_circle(w,k,B)
s=circumcircle(A,P,Q)
prove tangent_circle(u,s)
prove perpendicular(A,I,B,Q)
prove collinear(A,B,P)
GEO
check_proofs "$tmp/axis"
grep -Fq 'incenter.chord' "$tmp/out"

cat >"$tmp/arc" <<'GEO'
triangle(A,B,C)
I=incenter(A,B,C)
_N=arc_midpoint(B,A,C)
T=line_circle(line(I,_N),circumcircle(A,B,C),_N)
k=circumcircle(C,B,I)
M=midpoint(I,C)
l=circumcircle(I,T,M)
N=midpoint(I,B)
m=circumcircle(I,T,N)
d=diameter(A,I)
GEO
{ echo mode=proof; echo scope=used; cat "$tmp/arc"; cat <<'GEO'
prove cyclic(I,T,M,N)
prove tangent_circle(k,l)
prove tangent_circle(d,l)
prove tangent_circle(k,m)
prove tangent_circle(d,m)
GEO
} >"$tmp/check"
check_proofs "$tmp/check"
{ echo points=0; echo trials=2; echo tangencies=explicit; echo show_easy=true; echo show_equivalents=true; cat "$tmp/arc"; } |
    ./geo-writer >"$tmp/out"
test "$(grep -c '^tangent_circle(' "$tmp/out")" = 1
test "$(grep -c '^  equivalent: tangent_circle(' "$tmp/out")" = 2
test "$(grep -Ec '^  curve: circle #[0-9]+ l known\(I, T, M, N\)' "$tmp/out")" = 2

cat >"$tmp/classical" <<'GEO'
mode=proof
triangle(A,B,C)
M=midpoint(B,C)
N=midpoint(C,A)
D=foot(C,line(A,B))
J=excenter(A,B,C)
e=circle(J,foot(J,line(B,C)))
v=circumcircle(M,N,D)
w=circumcircle(A,B,C)
X=intersect(tangent(w,B),tangent(w,C))
prove tangent_circle(incircle(A,B,C),v)
prove tangent_circle(v,e)
prove angle(B,A,X,M,A,C)
GEO
check_proofs "$tmp/classical"
grep -Fq 'symmedian.isogonal' "$tmp/out"
grep -Fq 'feuerbach.tangency' "$tmp/out"

# Midpoints of antiparallels give the symmedian without any tangent.
cat >"$tmp/antiparallel" <<'GEO'
mode=proof
triangle(A,B,C)
X=point(line(A,B))
Y=line_circle(line(A,C),circumcircle(B,C,X),C)
M=midpoint(B,C)
N=midpoint(X,Y)
prove angle(B,A,N,M,A,C)
GEO
check_proofs "$tmp/antiparallel"
grep -Fq 'symmedian.antiparallel' "$tmp/out"

# Compact output has one representative and no hidden definitions.
{ echo points=0; echo show_easy=true; echo tangencies=explicit; cat "$tmp/A"; } |
    ./geo-writer >"$tmp/out"
test "$(grep -c '^tangent_' "$tmp/out")" = 1
if grep -q 'equivalent: tangent_' "$tmp/out"; then exit 1; fi

# The same line at two different contacts must stay in two families.
./geo-writer >"$tmp/different" <<'GEO'
points=0
show_easy=true
tangencies=explicit
triangle(A,B,C)
l=line(A,B)
P=foot(C,l)
w=circle(C,P)
v=diameter(C,P)
D=reflect_point(C,A)
Q=foot(D,l)
u=circle(D,Q)
GEO
test "$(grep -c '^tangent_' "$tmp/different")" = 2

# Endpoints and defining triples alone add no information to the CLI.
./geo-writer >"$tmp/anchors" <<'GEO'
points=0
show_easy=true
tangencies=explicit
triangle(A,B,C)
w=circumcircle(A,B,C)
l=tangent(w,A)
GEO
grep -q '^tangent_line(l, w)' "$tmp/anchors"
if grep -q '^  curve:' "$tmp/anchors"; then exit 1; fi
