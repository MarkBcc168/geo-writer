# Settings apply to this construction.
points = 30
seed = 17

triangle(A, B, C)
M = midpoint(B,C)
p = perp_bisector(A,M)
E = intersect(p, line(A,C))
F = intersect(p, line(A,B))
