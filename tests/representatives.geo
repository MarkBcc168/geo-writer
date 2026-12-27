# Replay fixed objects so the example is independent of the random sampler.
mode = generate
seed = 17
trials = 1
points = 0
symmetry = B, C
symmetric_only = true

triangle(A, B, C)
M = midpoint(B,C)
p = perpendicular_bisector(A,M)
E = intersect(p, line(A,C))
F = intersect(p, line(A,B))
_10 = parallelogram(B, C, A)
_11 = parallelogram(C, B, A)
_14 = midpoint(C, A)
_15 = midpoint(B, A)
_20 = circumcenter(_14, C, B)
_21 = circumcenter(_15, B, C)
_38 = reflect_point(A, M)
_57 = midpoint(_10, M)
_58 = midpoint(_11, M)
_63 = reflect_point(C, _20)
_64 = reflect_point(B, _21)
_103 = circumcenter(_38, B, A)
_104 = circumcenter(_38, C, A)
